#pragma once

// commandsQuickAccess.h —— 对位 VSCode src/vs/workbench/contrib/quickaccess/browser/commandsQuickAccess.ts：
// CommandsQuickAccessProvider 只负责给命令候选（MenuId.CommandPalette 贡献点）。
// 候选过滤、MRU 排序、分隔分组、accept 执行与 history 都在
// platform/quickinput/browser/commandsQuickAccess 的 AbstractCommandsQuickAccessProvider 里。

#include "platform/quickinput/browser/commandsQuickAccess.h"

#include <QString>
#include <vector>

namespace nextpilot::plotscope::commands {
class CommandsRegistry;
class KeybindingsRegistry;
} // namespace nextpilot::plotscope::commands

namespace nextpilot::plotscope::workbench {

class MenuRegistry;

class CommandsQuickAccessProvider final : public quickinput::AbstractCommandsQuickAccessProvider
{
public:
    CommandsQuickAccessProvider(commands::CommandsRegistry *commands, commands::KeybindingsRegistry *keybindings,
                                MenuRegistry *menuRegistry);

    QString placeholder() const override;

protected:
    // 对位基准 getGlobalCommandPicks()：命令候选来自 MenuId.CommandPalette 贡献点。
    std::vector<quickinput::ICommandQuickPick> getCommandPicks() const override;

private:
    MenuRegistry *m_menuRegistry;
};

} // namespace nextpilot::plotscope::workbench
