#pragma once

// 编辑器服务（VSCode 对位 workbench 侧 `EditorService`）：声明读回 + createEditor
// 转发 + 中央区页签摆放（摆放经 `Layout`），复用的 widget 簿记在本类内部。

#include "IEditorService.h"

#include <QHash>
#include <QPointer>

class QMainWindow;
class QWidget;

namespace nextpilot::plotscope::workbench {
class ViewRegistry;
}

namespace nextpilot::plotscope::workbench {

class EditorPart;
class Layout;

class EditorService final : public nextpilot::plotscope::workbench::IEditorService
{
public:
    EditorService(nextpilot::plotscope::workbench::ViewRegistry &views, Layout *layout, EditorPart *editor,
                  QMainWindow *window);

    QList<nextpilot::plotscope::workbench::ContributedCustomEditor> customEditors() const override;
    QString editorViewTypeFor(const nextpilot::plotscope::workbench::ResourceRef &ref) const override;
    nextpilot::plotscope::workbench::IEditorProvider *providerFor(const QString &viewType) const override;
    QWidget *openEditor(const QString &viewType, const nextpilot::plotscope::workbench::ResourceRef &ref) override;

private:
    nextpilot::plotscope::workbench::ViewRegistry &m_views;
    Layout *m_layout = nullptr;
    EditorPart *m_editor = nullptr;  // 借用
    QMainWindow *m_window = nullptr; // 借用

    // 资源键（uri + mime）→ 已打开的 widget；widget 被关后 QPointer 失效，下次重新摆放。
    // 同一 ResourceRef 必须复用页签，而不是由 provider 每次新建一个编辑器。
    QHash<QString, QPointer<QWidget>> m_openByRef;
};

} // namespace nextpilot::plotscope::workbench
