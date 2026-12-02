#pragma once

#include "workbench/common/editor/IEditorProvider.h"

#include <QHash>
#include <QPointer>

namespace nextpilot::plotscope::commands {
class ICommandService;
}

namespace nextpilot::plotscope::script {

class LuaEditorWidget;

class LuaEditorProvider final : public nextpilot::plotscope::workbench::IEditorProvider
{
public:
    explicit LuaEditorProvider(nextpilot::plotscope::commands::ICommandService &commands);

    bool canOpen(const nextpilot::plotscope::workbench::ResourceRef &ref) const override;
    QWidget *createEditor(const nextpilot::plotscope::workbench::ResourceRef &ref, QWidget *parent) override;
    bool save(const nextpilot::plotscope::workbench::ResourceRef &ref) override;
    bool isDirty() const override;
    void setDirtyCallback(std::function<void(bool)> callback) override;

private:
    nextpilot::plotscope::commands::ICommandService &m_commands;
    QHash<QString, QPointer<LuaEditorWidget>> m_editors;
    std::function<void(bool)> m_dirtyCallback;
};

} // namespace nextpilot::plotscope::script
