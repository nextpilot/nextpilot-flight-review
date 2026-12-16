#pragma once

// commandsQuickAccess.h —— 对位 VSCode src/vs/platform/quickinput/browser/commandsQuickAccess.ts：
// ICommandQuickPick / ICommandsQuickAccessOptions / AbstractCommandsQuickAccessProvider /
// CommandsHistory。
// 命令面板的公共面都在这一层：候选类型、MRU 排序、分隔符分组、accept 执行命令并记 history。
// 具体命令候选由子类给（workbench/contrib/quickaccess/browser/commandsQuickAccess 对位基准
// vs/workbench/contrib/quickaccess/browser/commandsQuickAccess.ts）。
// 未实现（如实标注）：基准的 TF-IDF 自然语言补充候选、buttons（齿轮配置键位）、
// history 的 storage 持久化——本仓 history 只在进程内 MRU。

#include "platform/quickinput/browser/pickerQuickAccess.h"

#include <QHash>
#include <QVariant>
#include <QString>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::commands {
class CommandsRegistry;
class KeybindingsRegistry;
} // namespace nextpilot::plotscope::commands

namespace nextpilot::plotscope::quickinput {

// 对位基准 ICommandQuickPick（extends IPickerQuickAccessItem）。
// 对位基准 ICommandQuickPick（extends IPickerQuickAccessItem）：本仓项的行为字段在
// IQuickPickItem 上（见 common/quickInput.h 语言差异注释），故字段直接继承。
struct ICommandQuickPick : IQuickPickItem
{
    QString commandId;
    QString commandWhen;
    QString commandAlias;
    QString commandDescription;
    QString commandCategory;
};

// 对位基准 ICommandsQuickAccessOptions。
struct ICommandsQuickAccessOptions : IPickerQuickAccessProviderOptions
{
    bool showAlias = false;
};

// 对位基准 CommandsHistory：最近执行的命令（MRU）。基准用 LRU + storage 持久化，
// 本仓只保留进程内顺序（未接 storage）。
class CommandsHistory
{
public:
    static int defaultCommandsHistoryLength(); // 基准 DEFAULT_COMMANDS_HISTORY_LENGTH = 50

    void setLimit(int limit);
    void push(const QString &commandId);
    int peek(const QString &commandId) const; // 未命中返回 0
    void remove(const QString &commandId);

private:
    int m_limit = defaultCommandsHistoryLength();
    QHash<QString, int> m_entries;
    int m_counter = 1;
};

// 对位基准 AbstractCommandsQuickAccessProvider：PREFIX = ">"，候选与执行都经这一层。
class AbstractCommandsQuickAccessProvider : public PickerQuickAccessProvider
{
public:
    static QString PREFIX();

    AbstractCommandsQuickAccessProvider(ICommandsQuickAccessOptions options, commands::CommandsRegistry *commands,
                                        commands::KeybindingsRegistry *keybindings);

protected:
    // 对位基准 getCommandPicks(token)：子类给命令候选全集（基准是 async，本仓同步）。
    virtual std::vector<ICommandQuickPick> getCommandPicks() const = 0;

    Picks getPicks(const QString &filter, const IQuickAccessProviderRunOptions &runOptions) override;

    commands::CommandsRegistry *commands() const { return m_commands; }
    commands::KeybindingsRegistry *keybindings() const { return m_keybindings; }

private:
    // 对位基准 toCommandPick：补齐 detail（别名）与 accept（执行命令 + 记 history）。
    ICommandQuickPick toCommandPick(const ICommandQuickPick &pick) const;
    // 对位基准 itemScore：label/description/detail 拼串与 id 各打一次分，取较高值。
    int commandScore(const ICommandQuickPick &pick, const QString &query, const QString &queryLower) const;

    ICommandsQuickAccessOptions m_options;
    commands::CommandsRegistry *m_commands;
    commands::KeybindingsRegistry *m_keybindings;
    mutable CommandsHistory m_commandsHistory;
};

// 对位基准 commandsQuickAccess.ts:360 ISerializedCommandHistory。
struct ISerializedCommandHistory
{
    std::optional<bool> usesLRU;
    QList<QPair<QString, int>> entries;
};

// 对位基准 commandsQuickAccess.ts:365 ICommandsQuickAccessConfiguration。
struct ICommandsQuickAccessConfiguration
{
    struct CommandPalette
    {
        int history = 0;
        bool preserveInput = false;
    };
    struct Workbench
    {
        CommandPalette commandPalette;
    };
    Workbench workbench;
};

} // namespace nextpilot::plotscope::quickinput
