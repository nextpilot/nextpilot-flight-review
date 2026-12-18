#pragma once

// dataset 通道 → VSCode ITextModel 的领域实现。
// 虚拟文本文档：URI = dataset:/<origin>/<table>/<column>；逻辑行 = 采样点；
// getLineContent(n) 惰性 FFI 取第 n 点，文本为 "t,value"；createSnapshot() 产出
// 视口 LOD 投影文本（每行 "x,min,max"）。C++ 侧不物化全列。

#include "Dataset.h"

#include "base/common/lifecycle.h"
#include "base/common/event.h"
#include "editor/common/model.h"
#include "editor/common/services/resolverService.h"
#include "platform/editor/common/editor.h"

#include <QStringList>
#include <QVector>

#include <memory>

namespace nextpilot::plotscope::dataengine {

// 四种内容来源 scheme 的单一真相：URI 解析（本文件）、provider 分支、内容来源声明
// （core.dataset 贡献）都从这里取，不各自写字面量。
inline constexpr char kDatasetScheme[] = "dataset";
inline constexpr char kFileScheme[] = "file";
inline constexpr char kStreamScheme[] = "stream";
inline constexpr char kSerialScheme[] = "serial";

// {dataset, file, stream, serial}：core.dataset 按此顺序向 ITextModelService 注册 provider。
QStringList datasetTextModelSchemes();

// dataset:/<origin>/<table>/<column>。origin 是数据集 id 或名字（由 provider 解析）。
struct DatasetResource
{
    QString origin;
    QString table;
    QString column;
    bool valid = false;
};

DatasetResource parseDatasetResource(const foundation::URI &uri);
foundation::URI makeDatasetResourceUri(const QString &origin, const QString &table, const QString &column);

// 对位 ITextSnapshot：read() 输出 LOD 投影的 CSV 文本，每行 "x,min,max"。
class DatasetTextSnapshot final : public editor::ITextSnapshot
{
public:
    explicit DatasetTextSnapshot(QVector<LodTriple> lod) : m_lod(std::move(lod)) {}
    QString read() const override;
    const QVector<LodTriple> &lod() const { return m_lod; }

private:
    QVector<LodTriple> m_lod;
};

// 对位 ITextModel：只读虚拟文本文档，逻辑行 = 一个采样点。
class DatasetChannelTextModel final : public editor::ITextModel
{
public:
    DatasetChannelTextModel(Dataset dataset, const QString &origin, const QString &table, const QString &column,
                            foundation::URI uri);

    const foundation::URI &uri() const override { return m_uri; }
    int getVersionId() const override;
    QString getValue() const override;
    std::unique_ptr<editor::ITextSnapshot> createSnapshot() const override;
    int getLineCount() const override;
    QString getLineContent(int lineNumber) const override;
    bool isReadonly() const override { return true; }
    foundation::Event<void> onDidChangeContent() const override { return foundation::eventNoneVoid(); }
    foundation::Event<void> onWillDispose() const override { return m_willDispose.event(); }
    void dispose() override;

    // 领域扩展：视口 LOD（供 createSnapshot 与脚本/代理读取）。
    QVector<LodTriple> lodMinMax(TimeNs t0Ns, TimeNs t1Ns, int px) const;
    const Dataset &dataset() const { return m_dataset; }
    const QString &tableName() const { return m_table; }
    const QString &columnName() const { return m_column; }

private:
    Dataset m_dataset;
    QString m_origin;
    QString m_table;
    QString m_column;
    foundation::URI m_uri;
    foundation::Emitter<void> m_willDispose;
    bool m_disposed = false;
};

} // namespace nextpilot::plotscope::dataengine
