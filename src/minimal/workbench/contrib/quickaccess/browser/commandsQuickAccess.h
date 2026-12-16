#pragma once

// commandsQuickAccess.h —— 对位 VSCode src/vs/workbench/contrib/quickaccess/browser/commandsQuickAccess.ts：
// CommandsQuickAccessProvider 是 ">" 前缀的命令候选来源，候选来自 MenuId.CommandPalette
// 贡献点（commandsQuickAccess.ts 的 getGlobalCommandPicks），接受即执行命令。

#include "base/common/cancellation.h"
#include "platform/quickinput/common/quickAccess.h"
#include "platform/quickinput/common/quickInput.h"

#include <QString>
#include <QStringList>
#include <memory>
#include <vector>

namespace nextpilot::plotscope::commands {
class CommandsRegistry;
class KeybindingsRegistry;
} // namespace nextpilot::plotscope::commands

namespace nextpilot::plotscope::workbench {

using nextpilot::plotscope::base::IDisposable;
using nextpilot::plotscope::foundation::CancellationToken;

class MenuRegistry;

class CommandsQuickAccessProvider final : public IQuickAccessProvider
{
public:
    CommandsQuickAccessProvider(commands::CommandsRegistry *commands, commands::KeybindingsRegistry *keybindings,
                                MenuRegistry *menuRegistry);

    QString prefix() const override;
    QString placeholder() const override;
    std::unique_ptr<IDisposable> provide(IQuickPick *picker, const CancellationToken &token,
                                         const IQuickAccessProviderRunOptions &options) override;

private:
    // 对位基准 getGlobalCommandPicks()：命令候选来自 MenuId.CommandPalette 贡献点。
    std::vector<IQuickPickItem> getGlobalCommandPicks() const;
    // 对位基准 getPicks() + scoreFuzzy：全集按输入值模糊打分过滤，MRU 命中项排前。
    std::vector<IQuickPickItem> getPicks(const QString &value) const;
    int itemScore(const IQuickPickItem &item, const QString &value, const QString &valueLower) const;

    commands::CommandsRegistry *m_commands;
    commands::KeybindingsRegistry *m_keybindings;
    MenuRegistry *m_menuRegistry;
    // 对位基准 commandHistory（commandsQuickAccess.ts）：最近执行的命令排前。
    mutable QStringList m_commandHistory;
};

} // namespace nextpilot::plotscope::workbench
