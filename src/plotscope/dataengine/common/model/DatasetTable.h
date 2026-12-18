#pragma once

// 数据集保活容器：纯 QMap<id, Dataset>，无独立机制、无信号、无 cpp。
//
// 退役说明（架构退约，非改名）：
//   - 旧 DatasetRegistry 的 find（按 id/名字/内容指纹）已下沉 Rust ps_catalog_*；
//     本容器不再持有"注册表"，只是 C++ 侧 PsDataset 所有权的保活点。
//   - 身份与发现归 Rust 内核，变更事件归宿主 service（对位 VSCode onDidChange）。
//   - IngestPipeline/Orchestrator 等低层组件只用它存/取数据集，不订阅事件。
//
// 所有权：Dataset 是 Rust PsDataset 的共享句柄（QSharedDataPointer），最后一个
// 引用释放时 ps_dataset_free；Rust catalog 里存的是 borrowed 句柄，故 add/remove/
// clear 必须与 ps_catalog_put/remove/clear 成对调用（由宿主 service 统一驱动）。

#include "plotscope/base/common/result.h"
#include "Dataset.h"
#include "plotscope/base/common/ErrorCodes.h"
#include "base/common/errors.h"

#include <QMap>
#include <QVector>

namespace nextpilot::plotscope::dataengine {
using nextpilot::plotscope::contrib::Error;
using nextpilot::plotscope::contrib::fail;
using nextpilot::plotscope::contrib::Result;

class DatasetTable : public QObject
{
    Q_OBJECT
public:
    explicit DatasetTable(QObject *parent = nullptr) : QObject(parent) {}
    ~DatasetTable() override
    {
        // 本实例的 id 从全局 catalog 摘除，避免多个 service 实例（测试/多窗口）
        // 的 id 空间互相污染；PsDataset 所有权仍由 m_table 释放。
        for (DatasetId id : m_table.keys())
            ps_catalog_remove(id);
    }

    // 数据集变更事件（对位 VSCode model onDidChange）：容器是唯一信号源，
    // 无论 add/remove 来自 service 命令还是低层摄取编排，UI 都能收到。
Q_SIGNALS:
    void datasetAdded(DatasetId id);
    void datasetRemoved(DatasetId id);

public:
    // 存一个数据集，返回分配 id；同步登记身份到 Rust catalog。
    DatasetId add(Dataset dataset)
    {
        const DatasetId id = m_nextId++;
        registerNative(id, dataset);
        m_table.insert(id, std::move(dataset));
        Q_EMIT datasetAdded(id);
        return id;
    }

    // 以指定展示名存入（脚本写回列等场景）：name 空则失败；数据集已有同名则原样存。
    // 注意：这与 findByName（下沉 Rust catalog）无关，只是 add 的「带名校验」入口。
    Result<DatasetId> addWithId(Dataset dataset, const QString &requestedName)
    {
        if (requestedName.isEmpty())
            return nextpilot::plotscope::contrib::fail(nextpilot::plotscope::foundation::err::Name,
                                                       QStringLiteral("数据集名为空"));
        if (!dataset.name().isEmpty() && dataset.name() != requestedName)
            dataset = Dataset(requestedName);
        return add(std::move(dataset));
    }

    // 以显式稳定 id 存入（录制/回放）。id 占用则失败。
    Result<DatasetId> addWithStableId(Dataset dataset, DatasetId id)
    {
        if (m_table.contains(id))
            return nextpilot::plotscope::contrib::fail(nextpilot::plotscope::foundation::err::DupId,
                                                       QStringLiteral("数据集 id 已存在: %1").arg(id));
        registerNative(id, dataset);
        m_table.insert(id, std::move(dataset));
        if (id >= m_nextId)
            m_nextId = id + 1;
        Q_EMIT datasetAdded(id);
        return id;
    }

    // 身份回填：sha 在 add 之后由摄取编排写入（真解析完才算得出），
    // 故写入后须调本方法把新身份同步到 Rust catalog，去重 find 才能命中。
    void syncIdentity(DatasetId id)
    {
        const Dataset *ds = get(id);
        if (!ds)
            return;
        ps_catalog_remove(id);
        registerNative(id, *ds);
    }

    // 内容寻址去重：find 下沉 Rust（按内容指纹 + 可选 parserId）。
    DatasetId findByContentSha256(const QString &sha256, const QString &parserId = QString()) const
    {
        if (sha256.isEmpty())
            return kInvalidDataset;
        const QByteArray sha = sha256.toUtf8();
        const QByteArray fmt = parserId.toUtf8();
        return ps_catalog_find_sha(sha.constData(), fmt.constData());
    }

    // 按展示名查（find 下沉 Rust）。
    DatasetId findByName(const QString &name) const
    {
        const QByteArray n = name.toUtf8();
        return ps_catalog_find_name(n.constData());
    }

    bool remove(DatasetId id)
    {
        if (m_table.remove(id) == 0)
            return false;
        ps_catalog_remove(id);
        Q_EMIT datasetRemoved(id);
        return true;
    }

    const Dataset *get(DatasetId id) const
    {
        auto it = m_table.constFind(id);
        return it == m_table.constEnd() ? nullptr : &it.value();
    }

    // 可变访问：仅限宿主级维护（refreshSchema / appendFrame）；作用于 kernel 本体。
    Dataset *getMutable(DatasetId id)
    {
        auto it = m_table.find(id);
        return it == m_table.end() ? nullptr : &it.value();
    }

    // 升序（保序口径与旧表一致，测试零改动）。
    QVector<DatasetId> ids() const
    {
        QVector<DatasetId> result;
        for (DatasetId id : m_table.keys())
            result.append(id);
        std::sort(result.begin(), result.end());
        return result;
    }

    int count() const { return m_table.count(); }

    QStringList keysAsStrings() const
    {
        QStringList out;
        for (DatasetId id : m_table.keys())
            out.append(QString::number(id));
        return out;
    }

    void clear()
    {
        const QList<DatasetId> all = m_table.keys();
        m_table.clear();
        ps_catalog_clear();
        m_nextId = 0;
        for (DatasetId id : all)
            Q_EMIT datasetRemoved(id);
    }

private:
    void registerNative(DatasetId id, const Dataset &dataset)
    {
        const QByteArray name = dataset.name().toUtf8();
        const QByteArray format = dataset.format().toUtf8();
        const QByteArray sha = dataset.contentSha256().toUtf8();
        ps_catalog_put(id, name.constData(), format.constData(), sha.constData(), dataset.nativeHandle());
    }

    QMap<DatasetId, Dataset> m_table;
    DatasetId m_nextId = 0;
};

} // namespace nextpilot::plotscope::dataengine
