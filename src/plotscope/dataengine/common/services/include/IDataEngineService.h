#pragma once

// 数据引擎取数口：对位 VSCode 的服务三件套——契约接口 + `registerSingleton(descriptor)` +
// `accessor.get(kDataEngineServiceId)`。它是数据引擎对工作台暴露的唯一入口，
// 内部持有的是运行时数据（打开的文档表 / 数据源实例 / 摄取编排 / 派生结果），
// 这些是对位 VSCode model/service 的会话期数据，不是私有机制。
//
// 派生结果（DerivedSeries）不再是独立 Service/Store 类，只是这里的普通运行时
// 结构：配方随工作区 sources 快照落 IStorageService，t/v 是会话期结果；
// VSCode 无"派生注册表"概念，故不另立契约/独立 cpp。

#include "platform/instantiation/common/instantiation.h"

#include "DatasetTable.h"
#include "IngestPipeline.h"
#include "IngestOrchestrator.h"

#include <QByteArray>
#include <QObject>
#include <QJsonObject>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>

#include <limits>

namespace nextpilot::plotscope::dataengine {

// 一条派生序列：会话期运行时数据（配方元数据 + t/v 结果缓存）。
// 普通结构体，不是 Service/Store/Registry，不继承 QObject，无独立 cpp。
struct DerivedSeries
{
    QString name;       // 展示名/访问名（如 "demo_flight.att.roll[rpy]"）
    int datasetId = -1; // 来源数据集（重放用）
    QString table;
    QString column;                                      // 来源主输入列（SISO）；MIMO 存第一个输入
    QString filterId;                                    // 派生算子（SISO）或 "quat_to_rpy"（MIMO）
    QJsonObject transform;                               // 统一变换请求（SISO transform 路径时非空）
    QJsonObject paramsJson;                              // 算子参数（SISO Rust 路径时非空）
    QVector<double> t;                                   // 结果缓存（秒）
    QVector<double> v;                                   // 结果缓存（值）
    QByteArray recipe;                                   // 配方指纹（inputs/interp/degrees/unwrap 序列化）
    qint64 waterUs = std::numeric_limits<qint64>::min(); // 增量水位（微秒 UTC）
};

// 派生序列集合：普通 QMap 容器，就地提供领域操作，不另立契约类/cpp。
// 对位 VSCode 里 model/service 内部的运行时数据容器，而非一个"注册表服务"。
class DerivedSeriesTable
{
public:
    QString registerSeries(const DerivedSeries &entry)
    {
        m_entries.insert(entry.name, entry); // 同名覆盖 = 刷新缓存
        return entry.name;
    }
    bool appendSeries(const QString &name, const QVector<double> &tNew, const QVector<double> &vNew, qint64 waterUs)
    {
        auto it = m_entries.find(name);
        if (it == m_entries.end())
            return false;
        it.value().t += tNew;
        it.value().v += vNew;
        it.value().waterUs = waterUs;
        return true;
    }
    const DerivedSeries *get(const QString &name) const
    {
        auto it = m_entries.constFind(name);
        return it == m_entries.constEnd() ? nullptr : &it.value();
    }
    bool remove(const QString &name) { return m_entries.remove(name) > 0; }
    int removeAllForDataset(int datasetId)
    {
        int removed = 0;
        const auto keys = m_entries.keys();
        for (const QString &k : keys)
            if (m_entries.value(k).datasetId == datasetId && m_entries.remove(k) > 0)
                ++removed;
        return removed;
    }
    QStringList names() const { return m_entries.keys(); }
    QVector<DerivedSeries> all() const
    {
        const auto vals = m_entries.values();
        return QVector<DerivedSeries>(vals.cbegin(), vals.cend());
    }
    int count() const { return m_entries.count(); }

private:
    QMap<QString, DerivedSeries> m_entries;
};

class IDataEngineService
{
public:
    virtual ~IDataEngineService() = default;

    virtual dataset::DatasetTable &datasets() = 0;
    virtual const dataset::DatasetTable &datasets() const = 0;
    virtual context::IngestPipeline &pipeline() = 0;
    virtual context::IngestOrchestrator &orchestrator() = 0;
    virtual DerivedSeriesTable &derived() = 0;
};

constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<IDataEngineService> kDataEngineServiceId{
    "dataengine.service"};

} // namespace nextpilot::plotscope::dataengine
