#pragma once

// 数据文件只读查看器 provider：`Reopen Editor With...` 选中「数据文件」后，
// 按后缀取解析器，分块喂成临时数据集，用只读表格展示。
//
// 选型对位 VSCode：本 provider 声明为 `priority = option`，不参与默认裁决，
// 也不提供 canOpen 这类私有裁决口——打不开时在 createEditor 里给可见错误页。
//
// 数据不进 DatasetTable：查看器不占数据源 id、不写缓存，页签关闭即释放。
// 同一路径的多个页签共用一份解析结果；缓存只持 weak_ptr，最后一个页签关掉后
// 数据集随强引用归零而析构，不需要额外的生命周期回调。

#include "workbench/common/editor/editorInput.h"

#include <QHash>
#include <QString>

#include <memory>

namespace nextpilot::plotscope::data {

class DataFileViewerProvider final : public nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    DataFileViewerProvider() = default;
    ~DataFileViewerProvider() override = default;

    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override;

    // 只读查看：无脏态、无保存。
    bool isDirty() const override { return false; }
    bool readonly() const override { return true; }

    // 一次解析的产物：临时数据集 + 展示用表名。定义在 .cpp，调用方只持共享指针。
    struct CacheEntry;

    // 诊断/验收：解析次数、仍被页签引用的缓存条目数、最近一次失败原因。
    int parseCount() const { return m_parses; }
    int cachedCount();
    QString lastError() const { return m_lastError; }

private:
    // 取该路径的解析结果：命中缓存直接复用，否则解析一次并登记弱引用。
    std::shared_ptr<CacheEntry> acquire(const QString &path);
    bool parse(const QString &path, std::shared_ptr<CacheEntry> *out);
    // 打不开时的可见失败页（对位基准 openCustomDocument 失败的错误呈现）。
    static QWidget *errorPage(QWidget *parent, const QString &message);

    QHash<QString, std::weak_ptr<CacheEntry>> m_cache;
    int m_parses = 0;
    QString m_lastError;
};

} // namespace nextpilot::plotscope::data