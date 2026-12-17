#pragma once

// CommandService：命令执行服务（VSCode 对位 `vs/platform/commands/common/commands.ts`
// 的 CommandService / CommandsRegistry）。
//
// 职责：
//   - 命令表：委托 `CommandsRegistry`（id → handler，VSCode `CommandsRegistry` 同口径）；
//     CommandService 不另存一份 id 表，只把 ICommandService 的入口接到它上面；
//   - 系统命令：组合根/工作台内置动作注册的 handler（不归属任何可卸载扩展），
//     与扩展命令共用同一条 `execute` 路径，不存在第二条执行面；
//   - 执行：`executeCommand(id, args)` 单入口，把 (id, args) 交给命令表的 handler。
//
// 命名全部对齐 VSCode：命令＝处理器（registerCommand），没有独立的意图处理器池。

#include "platform/commands/common/commands.h"
#include "platform/commands/common/commands.h"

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

    // registerAction2 通道：对位 VSCode ICommandHandler（首参 ServicesAccessor）。
    // 组合根注入 accessor provider，供进程级命令表执行 accessor handler 时取服务。
    // registerCommand 返回 IDisposable（对位基准），dispose 即撤销本次注册。
    std::unique_ptr<base::IDisposable> registerAction(const QString &id, ICommandHandler handler)
    {
        return m_registry.registerCommand(id, std::move(handler));
    }
    void setAccessorProvider(CommandsRegistry::AccessorProvider provider)
    {
        m_registry.setAccessorProvider(std::move(provider));
    }

    // ---- ICommandService（基准只有 executeCommand）----
    // 对位基准 Promise<R | undefined>：成功返回有效 QVariant；失败返回 invalid QVariant
    // 并经 foundation::onUnexpectedError 上报（C++ 无 Promise.reject 的等价承载）。
    QVariant executeCommand(const QString &id, const QVariantMap &args) override;

private:
    CommandsRegistry &m_registry;
};

} // namespace nextpilot::plotscope::commands
