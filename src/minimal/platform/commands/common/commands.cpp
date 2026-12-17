#include "platform/commands/common/commands.h"

#include <QDebug>

#include <algorithm>
#include <exception>

namespace nextpilot::plotscope::commands {

// 对位基准 commands.ts:87-98：metadata.args 非空时，把参数约束校验编进 handler。
// 基准在每个 arg 上取 constraint，运行期 validateConstraints(args, constraints)。
// C++ 承载：constraint 是类型名字符串，按 QVariant 的实际类型做宽松校验；
// 未给 constraint 的参数跳过。校验失败抛异常，由 executeById 统一转 invalid QVariant。
ICommandHandler CommandsRegistry::withArgumentValidation(ICommandHandler handler, const ICommandMetadata &metadata)
{
    if (metadata.args.isEmpty())
        return handler;

    const QList<ICommandArgument> args = metadata.args;
    return [handler = std::move(handler), args](const ::nextpilot::plotscope::instantiation::ServicesAccessor &accessor,
                                                const QVariantMap &callArgs) -> QVariant {
        for (int i = 0; i < args.size(); ++i)
        {
            const QString &constraint = args.at(i).constraint;
            if (constraint.isEmpty())
                continue;
            // QVariantMap 无位置语义：按参数名取；缺失则跳过必填校验（由 handler 自行决定）。
            const QVariant value = callArgs.value(args.at(i).name);
            if (!value.isValid())
            {
                if (!args.at(i).isOptional)
                    throw std::runtime_error(
                        QStringLiteral("missing command argument: %1").arg(args.at(i).name).toStdString());
                continue;
            }
            // 对位基准 `typeof arg !== constraint` 的严格类型校验：
            // 不用 canConvert（int 可转 string 会误放行），按 QVariant 实际类型判定。
            const int type = value.typeId();
            bool ok = true;
            if (constraint == QStringLiteral("string"))
                ok = (type == QMetaType::QString);
            else if (constraint == QStringLiteral("number"))
                ok = (type == QMetaType::Int || type == QMetaType::LongLong || type == QMetaType::Double ||
                      type == QMetaType::Float);
            else if (constraint == QStringLiteral("boolean"))
                ok = (type == QMetaType::Bool);
            else if (constraint == QStringLiteral("array"))
                ok = (type == QMetaType::QVariantList || value.canConvert(QMetaType::QVariantList));
            else if (constraint == QStringLiteral("object"))
                ok = (type == QMetaType::QVariantMap || value.canConvert(QMetaType::QVariantMap));
            if (!ok)
                throw std::runtime_error(
                    QStringLiteral("argument does not match constraint: %1").arg(constraint).toStdString());
        }
        return handler(accessor, callArgs);
    };
}

std::unique_ptr<base::IDisposable> CommandsRegistry::registerCommand(const QString &id, CommandHandler handler)
{
    // 便捷形态包装成基准 ICommandHandler（首参 accessor 忽略）。
    return registerCommand(
        ICommand{id,
                 [handler = std::move(handler)](const ::nextpilot::plotscope::instantiation::ServicesAccessor &,
                                                const QVariantMap &args) -> QVariant { return handler(args); },
                 nullptr});
}

std::unique_ptr<base::IDisposable> CommandsRegistry::registerCommand(const QString &id, ICommandHandler handler)
{
    return registerCommand(ICommand{id, std::move(handler), nullptr});
}

std::unique_ptr<base::IDisposable> CommandsRegistry::registerCommand(const ICommand &command)
{
    if (command.id.isEmpty() || !command.handler)
        return base::toDisposable([] {});

    // 对位基准 commands.ts:87-98：metadata.args 非空时包装校验。
    ICommand stored = command;
    if (command.metadata)
        stored.handler = withArgumentValidation(std::move(stored.handler), *command.metadata);

    // 对位基准 commands.ts:103-109：LinkedList.unshift（后注册优先）。
    const quint64 token = m_nextToken++;
    QList<Entry> &list = m_commands[command.id];
    list.prepend(Entry{token, std::move(stored)});

    // 对位基准 commands.ts:111-117：返回的 disposable 只移除本次注册的那一条。
    const QString id = command.id;
    auto disposable = base::toDisposable([this, id, token]() {
        QList<Entry> &entries = m_commands[id];
        for (int i = 0; i < entries.size(); ++i)
            if (entries.at(i).token == token)
            {
                entries.removeAt(i);
                break;
            }
        // 对位基准 `if (command?.isEmpty()) this._commands.delete(id)`。
        if (entries.isEmpty())
            m_commands.remove(id);
    });

    // 对位基准 commands.ts:119-120：fire onDidRegisterCommand(id)。
    const auto listeners = m_didRegisterListeners; // 快照，避免回调内增删导致迭代失效
    for (const ListenerEntry &listener : listeners)
        if (listener.listener)
            listener.listener(id);

    return disposable;
}

std::unique_ptr<base::IDisposable> CommandsRegistry::registerCommandAlias(const QString &oldId, const QString &newId)
{
    // 对位基准 commands.ts:125-127：注册 oldId，handler 转发到 newId。
    // 基准经 accessor.get(ICommandService).executeCommand(newId, ...args)；本仓直接
    // 用 registry.executeById(newId, args)（executeCommand 的门面就委托它），语义一致。
    return registerCommand(
        oldId,
        [this, newId](const ::nextpilot::plotscope::instantiation::ServicesAccessor &,
                      const QVariantMap &args) -> QVariant { return executeById(newId, args, nullptr); });
}

std::unique_ptr<base::IDisposable> CommandsRegistry::onDidRegisterCommand(CommandListener listener)
{
    if (!listener)
        return base::toDisposable([] {});
    const quint64 token = m_nextListenerToken++;
    m_didRegisterListeners.append(ListenerEntry{token, std::move(listener)});
    return base::toDisposable([this, token]() {
        for (int i = 0; i < m_didRegisterListeners.size(); ++i)
            if (m_didRegisterListeners.at(i).token == token)
            {
                m_didRegisterListeners.removeAt(i);
                break;
            }
    });
}

std::optional<ICommand> CommandsRegistry::getCommand(const QString &id) const
{
    // 对位基准 commands.ts:129-135：取 LinkedList 第一个（最近注册）。
    const auto it = m_commands.constFind(id);
    if (it == m_commands.constEnd() || it.value().isEmpty())
        return std::nullopt;
    return it.value().first().command;
}

ICommandsMap CommandsRegistry::getCommands() const
{
    // 对位基准 commands.ts:137-146：每个 key 取 getCommand。
    ICommandsMap result;
    for (auto it = m_commands.constBegin(); it != m_commands.constEnd(); ++it)
        if (auto command = getCommand(it.key()))
            result.insert(it.key(), *command);
    return result;
}

QStringList CommandsRegistry::commandIds() const
{
    QStringList out;
    for (auto it = m_commands.constBegin(); it != m_commands.constEnd(); ++it)
        if (!it.value().isEmpty())
            out.append(it.key());
    out.sort();
    return out;
}

QVariant CommandsRegistry::executeById(const QString &id, const QVariantMap &args, QString *error) const
{
    // 对位基准 `_tryExecuteCommand`（commandService.ts:92-105）：
    //   - 未注册：Promise.reject(new Error(`command '${id}' not found`)) → C++ 返回 invalid QVariant
    //   - handler 抛异常：catch → re-reject → C++ 返回 invalid QVariant，消息经 error 带回
    //   - 成功：Promise.resolve(result) → C++ 返回有效 QVariant
    const auto command = getCommand(id);
    if (!command)
    {
        if (error)
            *error = QStringLiteral("command '%1' not found").arg(id);
        return QVariant();
    }
    try
    {
        const ::nextpilot::plotscope::instantiation::ServicesAccessor accessor =
            m_accessorProvider ? m_accessorProvider() : ::nextpilot::plotscope::instantiation::ServicesAccessor{};
        return command->handler(accessor, args);
    }
    catch (const std::exception &e)
    {
        if (error)
            *error = QString::fromUtf8(e.what());
        return QVariant();
    }
}

bool CommandsRegistry::execute(const QString &id, QString *error)
{
    // VSCode 口径：命令的可执行面就是它的 handler；条件由菜单元数据在工作台入口求值。
    const bool found = hasHandler(id);
    (void)executeById(id, {}, error);
    return found;
}

bool CommandsRegistry::addCommandPresentation(const CommandPresentation &presentation)
{
    // 按 command id 唯一；菜单项可用 actionId 共享同一命令而不重复呈现记录。
    if (presentation.id.isEmpty() || presentation.title.isEmpty() || getCommandPresentation(presentation.id))
        return false;
    m_presentations.append(presentation);
    return true;
}

int CommandsRegistry::removeCommandPresentations(const QString &provider)
{
    int removed = 0;
    for (int i = static_cast<int>(m_presentations.size()) - 1; i >= 0; --i)
        if (m_presentations.at(i).provider == provider)
        {
            m_presentations.removeAt(i);
            ++removed;
        }
    return removed;
}

const CommandPresentation *CommandsRegistry::getCommandPresentation(const QString &id) const
{
    for (const CommandPresentation &presentation : m_presentations)
        if (presentation.id == id)
            return &presentation;
    return nullptr;
}

CommandsRegistry &commandsRegistry()
{
    static CommandsRegistry instance;
    return instance;
}

} // namespace nextpilot::plotscope::commands
