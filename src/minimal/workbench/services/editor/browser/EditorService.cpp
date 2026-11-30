#include "EditorService.h"

#include "parts/editor/EditorPart.h"
#include "parts/Layout.h"
#include "workbench/common/views/ViewRegistry.h"

#include <QMainWindow>

namespace nextpilot::plotscope::workbench {

using namespace nextpilot::plotscope::workbench;

EditorService::EditorService(ViewRegistry &views, Layout *layout, EditorPart *editor, QMainWindow *window)
    : m_views(views), m_layout(layout), m_editor(editor), m_window(window)
{
}

QList<ContributedCustomEditor> EditorService::customEditors() const { return m_views.allCustomEditors(); }

QString EditorService::editorViewTypeFor(const ResourceRef &ref) const { return m_views.editorViewTypeFor(ref); }

IEditorProvider *EditorService::providerFor(const QString &viewType) const { return m_views.editorProvider(viewType); }

QWidget *EditorService::openEditor(const QString &viewType, const ResourceRef &ref)
{
    if (viewType.isEmpty())
        return nullptr;
    // parent = 中央区宿主；不留浮窗再 reparent。
    QWidget *parent = m_layout ? m_layout->dockHost(m_window, m_editor) : m_window;
    IEditorProvider *provider = m_views.editorProvider(viewType);
    if (provider == nullptr || !provider->canOpen(ref))
        return nullptr;
    QWidget *widget = provider->createEditor(ref, parent);
    if (!widget)
        return nullptr;
    // 同一 ref 复用同页签（provider 保证同 ref 返回同 widget）：已 dock 的只置前。
    if (QPointer<QWidget> existing = m_open.value(widget); !existing.isNull())
    {
        if (m_layout)
            m_layout->focusPanel(widget);
        return widget;
    }
    // 页签标题：ref.title（资源名）优先，空则回退声明里的 displayName。
    QString title = ref.title;
    if (title.isEmpty())
    {
        for (const ContributedCustomEditor &editor : m_views.allCustomEditors())
        {
            if (editor.viewType == viewType)
            {
                title = editor.displayName;
                break;
            }
        }
    }
    if (m_layout)
        m_layout->setCentralContent(widget, title);
    m_open.insert(widget, widget);
    return widget;
}

} // namespace nextpilot::plotscope::workbench
