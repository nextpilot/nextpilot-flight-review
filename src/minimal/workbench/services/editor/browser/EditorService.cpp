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

    // 同一 ResourceRef 复用同页签：先查资源键，再决定是否让 provider 新建。
    const QString refKey = ref.uri + QLatin1Char('\n') + ref.mime;
    auto existing = m_openByRef.find(refKey);
    if (existing != m_openByRef.end())
    {
        if (!existing->isNull())
        {
            // 命中已有页签：它可能在非激活组里，先把该组激活再置前，
            // 否则用户看到的是"打开成功但画面没跟过去"。
            if (m_editor)
                m_editor->activateGroupOf(*existing);
            if (m_layout)
                m_layout->focusPanel(*existing);
            return *existing;
        }
        m_openByRef.erase(existing); // 页签已销毁：顺手清理过期键，避免 map 只增不减
    }

    QWidget *widget = provider->createEditor(ref, parent);
    if (!widget)
        return nullptr;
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
    m_openByRef.insert(refKey, widget);
    return widget;
}

} // namespace nextpilot::plotscope::workbench
