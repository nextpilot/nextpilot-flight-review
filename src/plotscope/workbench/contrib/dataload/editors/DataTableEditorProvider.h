#pragma once

// 数据表格页作为 customEditor provider：对位 Plot/ProtocolEditorProvider 契约形状。
// 只接管 dataset:/<id>/<table> 资源，视图用 DataTableModel 懒加载分页；只读，无脏态/保存。

#include "platform/instantiation/common/instantiation.h"
#include "workbench/common/editor/editorInput.h"

#include <QHash>
#include <QPointer>

class QTableView;

namespace nextpilot::plotscope::data {

class DataTableEditorProvider final : public nextpilot::plotscope::workbench::CustomTextEditorProvider
{
public:
    using ServicesAccessor = nextpilot::plotscope::instantiation::ServicesAccessor;
    // 对位 VSCode 编辑器 provider 构造注入：从 services accessor 取数据领域服务，
    // 经 DI 契约取数，不经进程级全局指针。
    DataTableEditorProvider() = default;
    explicit DataTableEditorProvider(const ServicesAccessor &accessor) : m_accessor(accessor) {}

    bool canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const override;
    QWidget *createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref, QWidget *parent) override;

    // 数据表格只读：无脏态、无保存。
    bool save(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    bool saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) override;
    bool isDirty() const override { return false; }
    bool readonly() const override { return true; }
    void setDirtyCallback(std::function<void(bool)> callback) override;

private:
    ServicesAccessor m_accessor;
    QHash<QString, QPointer<QTableView>> m_editors;
};

} // namespace nextpilot::plotscope::data
