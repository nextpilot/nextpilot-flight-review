#pragma once

#include <QDialog>
#include <QString>
#include <QStringList>

#include "platform/actions/common/MenuRegistry.h"
#include "platform/commands/common/CommandsRegistry.h"
#include "keybinding/KeybindingsRegistry.h"

#include <functional>

class QLabel;
class QTableWidget;

namespace nextpilot::plotscope::workbench {

using commands::CommandsRegistry;
using commands::KeybindingConflict;
using commands::KeybindingsRegistry;
using CommandMetadata = commands::CommandMetadata;

// 快捷键编辑器：逐条命令改当前序列，留空恢复默认。
class KeybindingDialog : public QDialog
{
public:
    using SaveHandler = std::function<void()>;

    KeybindingDialog(CommandsRegistry &commands, KeybindingsRegistry &bindings, QWidget *parent = nullptr);

    void setSaveHandler(SaveHandler handler) { m_saveHandler = std::move(handler); }
    QStringList editedSequences() const;
    QStringList conflictMessages() const;

private:
    void save();

    CommandsRegistry &m_commands;
    KeybindingsRegistry &m_bindings;
    SaveHandler m_saveHandler;
    QTableWidget *m_table = nullptr;
    QLabel *m_conflicts = nullptr;
};

} // namespace nextpilot::plotscope::workbench
