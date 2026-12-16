#include "workbench/contrib/quickaccess/browser/commandsQuickAccess.h"

#include "base/common/lifecycle.h"
#include "platform/actions/common/actions.h"
#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/keybinding/common/keybindingsRegistry.h"

#include <QHash>
#include <QStringList>

namespace nextpilot::plotscope::workbench {

CommandsQuickAccessProvider::CommandsQuickAccessProvider(commands::CommandsRegistry *commands,
                                                         commands::KeybindingsRegistry *keybindings,
                                                         MenuRegistry *menuRegistry)
    : AbstractCommandsQuickAccessProvider(quickinput::ICommandsQuickAccessOptions{}, commands, keybindings),
      m_menuRegistry(menuRegistry)
{
}

QString CommandsQuickAccessProvider::placeholder() const { return QStringLiteral("输入命令名或关键字…"); }

std::vector<quickinput::ICommandQuickPick> CommandsQuickAccessProvider::getCommandPicks() const
{
    std::vector<quickinput::ICommandQuickPick> picks;
    if (!commands() || !keybindings() || !m_menuRegistry)
        return picks;

    QHash<QString, QStringList> conflicts;
    for (const commands::KeybindingConflict &conflict : keybindings()->conflicts())
        for (const QString &id : conflict.commandIds)
            conflicts[id] << conflict.sequence;

    // 对位基准 CommandsQuickAccessProvider.getGlobalCommandPicks()：
    //   `menuService.getMenuActions(MenuId.CommandPalette, ...)` —— 命令面板的候选来自
    //   MenuRegistry 的 MenuId.CommandPalette 贡献点，不再全量遍历命令注册表。
    const QList<RibbonMenuItem> contributed = m_menuRegistry->getMenuItems(MenuId::commandPalette());
    for (const RibbonMenuItem &menuItem : contributed)
    {
        const QString id = menuItem.command;
        if (id.isEmpty())
            continue;
        // 只贡献但未声明元数据的命令不入面板（对位基准 action.item.title 缺失时跳过）。
        const commands::CommandPresentation *command = commands()->getCommandPresentation(id);
        if (!command)
            continue;

        quickinput::ICommandQuickPick pick;
        pick.commandId = id;
        // 对位基准 getCommandLabel：有 category 时拼成 "{category}: {title}"。
        pick.label = command->category.isEmpty() ? command->title
                                                 : QStringLiteral("%1: %2").arg(command->category, command->title);
        // 对位基准 item.keybinding：本仓 IQuickPickItem 没有 keybinding 字段，键位放 description。
        pick.description = keybindings()->sequenceFor(id);
        if (conflicts.contains(id))
            pick.description += QStringLiteral(" (冲突)");
        pick.commandCategory = command->category;

        // when 取菜单项 precondition（基准 command.precondition），回落 metadata.when。
        const QString when = menuItem.when.isEmpty() ? command->when : menuItem.when;
        pick.commandWhen = when;
        if (!when.isEmpty())
        {
            const commands::ContextKeyExpr expr = commands::contextKeyService().whenExpr(when);
            if (!expr.evaluate(commands::contextKeyService()))
            {
                pick.pickable = false;
                pick.description = QStringLiteral("条件不满足：%1").arg(when);
            }
        }
        if (pick.pickable && command->enabledState && !command->enabledState() && command->disabledReason)
        {
            pick.pickable = false;
            pick.description = command->disabledReason();
        }

        picks.push_back(pick);
    }
    return picks;
}

} // namespace nextpilot::plotscope::workbench
