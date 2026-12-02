#include "LuaEditorProvider.h"

#include "LuaEditorWidget.h"

namespace nextpilot::plotscope::script {

LuaEditorProvider::LuaEditorProvider(nextpilot::plotscope::commands::ICommandService &commands) : m_commands(commands)
{
}

bool LuaEditorProvider::canOpen(const nextpilot::plotscope::workbench::ResourceRef &ref) const
{
    return ref.uri.endsWith(QStringLiteral(".lua"), Qt::CaseInsensitive);
}

QWidget *LuaEditorProvider::createEditor(const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent)
{
    auto *editor = new LuaEditorWidget(m_commands, ref, parent);
    editor->setDirtyCallback([this](bool dirty) {
        if (m_dirtyCallback)
            m_dirtyCallback(dirty);
    });
    m_editors.insert(ref.uri, editor);
    return editor;
}

bool LuaEditorProvider::save(const nextpilot::plotscope::workbench::ResourceRef &ref)
{
    LuaEditorWidget *editor = m_editors.value(ref.uri).data();
    return editor && editor->save();
}

bool LuaEditorProvider::isDirty() const
{
    for (const auto &editor : m_editors)
        if (editor && editor->dirty())
            return true;
    return false;
}

void LuaEditorProvider::setDirtyCallback(std::function<void(bool)> callback) { m_dirtyCallback = std::move(callback); }

} // namespace nextpilot::plotscope::script
