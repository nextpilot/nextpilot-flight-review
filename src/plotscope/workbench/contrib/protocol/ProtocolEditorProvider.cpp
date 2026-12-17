#include "ProtocolEditorProvider.h"

#include "ProtocolEditorWidget.h"

namespace nextpilot::plotscope::protocol {

ProtocolEditorProvider::ProtocolEditorProvider(nextpilot::plotscope::workbench::IThemeService *theme) : m_theme(theme)
{
}

bool ProtocolEditorProvider::canOpen(const nextpilot::plotscope::workbench::IResourceEditorInput &ref) const
{
    return ref.resource.endsWith(QStringLiteral(".psproto"), Qt::CaseInsensitive);
}

QWidget *ProtocolEditorProvider::createEditor(const nextpilot::plotscope::workbench::IResourceEditorInput &ref,
                                              QWidget *parent)
{
    auto *editor = new ProtocolEditorWidget(m_theme, ref, parent);
    editor->setDirtyCallback([this](bool dirty) {
        if (m_dirtyCallback)
            m_dirtyCallback(dirty);
    });
    m_editors.insert(ref.resource, editor);
    return editor;
}

bool ProtocolEditorProvider::save(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    ProtocolEditorWidget *editor = m_editors.value(ref.resource).data();
    return editor && editor->save();
}

bool ProtocolEditorProvider::saveAs(const nextpilot::plotscope::workbench::IResourceEditorInput &ref)
{
    for (auto it = m_editors.begin(); it != m_editors.end(); ++it)
    {
        ProtocolEditorWidget *editor = it.value().data();
        if (!editor)
            continue;
        const QString oldKey = it.key();
        if (!editor->saveAs(ref))
            continue;
        if (ref.resource != oldKey)
        {
            m_editors.remove(oldKey);
            m_editors.insert(ref.resource, editor);
        }
        return true;
    }
    return false;
}

bool ProtocolEditorProvider::isDirty() const
{
    for (const auto &editor : m_editors)
        if (editor && editor->dirty())
            return true;
    return false;
}

bool ProtocolEditorProvider::readonly() const { return false; }

void ProtocolEditorProvider::setDirtyCallback(std::function<void(bool)> callback)
{
    m_dirtyCallback = std::move(callback);
}

} // namespace nextpilot::plotscope::protocol
