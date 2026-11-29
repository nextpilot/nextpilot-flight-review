#pragma once

// 编辑器服务（VSCode 对位 workbench 侧 `EditorService`）：声明读回 + createEditor
// 转发 + 中央区页签摆放（摆放经 `Layout`），复用的 widget 簿记在本类内部。

#include "IEditorService.h"

#include <QHash>
#include <QPointer>

class QMainWindow;
class QWidget;

namespace nextpilot::plotscope::registry {
class ViewRegistry;
}

namespace nextpilot::plotscope::gui {

class EditorPart;
class Layout;

class EditorService final : public nextpilot::plotscope::workbench::IEditorService
{
public:
    EditorService(nextpilot::plotscope::registry::ViewRegistry &views, Layout *layout, EditorPart *editor,
                  QMainWindow *window);

    QList<nextpilot::plotscope::registry::ContributedCustomEditor> customEditors() const override;
    QString editorViewTypeFor(const nextpilot::plotscope::registry::ResourceRef &ref) const override;
    nextpilot::plotscope::registry::IEditorProvider *providerFor(const QString &viewType) const override;
    QWidget *openEditor(const QString &viewType, const nextpilot::plotscope::registry::ResourceRef &ref) override;

private:
    nextpilot::plotscope::registry::ViewRegistry &m_views;
    Layout *m_layout = nullptr;
    EditorPart *m_editor = nullptr;  // 借用
    QMainWindow *m_window = nullptr; // 借用

    // 已 dock 的 widget → 自身（widget 被关后 QPointer 失效，下次重新摆放）。
    QHash<QWidget *, QPointer<QWidget>> m_open;
};

} // namespace nextpilot::plotscope::gui
