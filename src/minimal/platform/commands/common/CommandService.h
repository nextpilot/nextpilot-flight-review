#pragma once

// CommandService：命令执行服务（VSCode 对位 `vs/platform/commands/common/commands.ts`
// 的 CommandService / CommandsRegistry）。
//
// 职责：
//   - 命令表：委托 `CommandsRegistry`（id → handler，VSCode `CommandsRegistry` 同口径）；
//     CommandService 不另存一份 id 表，只把 ICommands 的入口接到它上面；
//   - 系统命令：组合根/工作台内置动作注册的 handler（不归属任何可卸载扩展），
//     与扩展命令共用同一条 `execute` 路径，不存在第二条执行面；
//   - 执行：`executeCommand(id, args)` 单入口，把 (id, args) 交给命令表的 handler。
//
// 命名全部对齐 VSCode：命令＝处理器（registerCommand），没有独立的意图处理器池。

#include "platform/commands/common/CommandsRegistry.h"
#include "platform/commands/common/ICommandService.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

namespace nextpilot::plotscope::commands {

class CommandService final : public ICommandService
{
public:
    // registry 由组合根持有，二者同生命周期；CommandService 只做门面与命令派发。
    explicit CommandService(CommandsRegistry &registry) : m_registry(registry) {}

    CommandsRegistry &registry() { return m_registry; }
    const CommandsRegistry &registry() const { return m_registry; }

    // ---- ICommandService ----
    bool registerCommand(const QString &id, CommandHandler h) override;
    nextpilot::plotscope::foundation::Result<QVariant> executeCommand(const QString &id,
                                                                      const QVariantMap &args) override;
    bool unregisterCommand(const QString &id) override;

    bool addCommandMetadata(const CommandMetadata &metadata) override;
    int removeCommandMetadata(const QString &owner) override;
    const CommandMetadata *getCommandMetadata(const QString &id) const override;
    QList<CommandMetadata> commandMetadata() const override;

    // 已注册命令列表（命令表 ∪ 系统命令声明的 ops），供 ai.tools / 诊断。
    QStringList commandIds() const;
    int commandCount() const { return m_registry.count(); }

private:
    CommandsRegistry &m_registry;
};

} // namespace nextpilot::plotscope::commands
