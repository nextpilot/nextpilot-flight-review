#include "command/CommandsRegistry.h"

#include <QDebug>

namespace nextpilot::plotscope::command {

bool CommandsRegistry::add(const CommandDescriptor &command)
{
    // 描述表只承载"命令长什么样"：id + 标题是硬要求，其余字段可缺省。
    if (command.id.isEmpty() || command.title.isEmpty())
        return false;
    for (const CommandDescriptor &existing : m_commands)
        if (existing.id == command.id)
            return false;

    m_commands.append(command);

    // 装载期编译一次：同一个 when 串在多条命令间共享同一个编译结果。
    QString parseError;
    const ContextKeyExpr compiled = compileCached(command.when, &parseError);
    m_whenById.insert(command.id, compiled);
    return true;
}

bool CommandsRegistry::remove(const QString &id)
{
    for (int i = 0; i < m_commands.size(); ++i)
    {
        if (m_commands.at(i).id == id)
        {
            m_commands.removeAt(i);
            m_whenById.remove(id);
            m_handlers.remove(id);
            return true;
        }
    }
    return false;
}

ContextKeyExpr CommandsRegistry::compileCached(const QString &source, QString *error)
{
    const auto it = m_whenCache.constFind(source);
    if (it != m_whenCache.constEnd())
        return it.value();

    const ContextKeyExpr compiled = ContextKeyExpr::compile(source, error);
    m_whenCache.insert(source, compiled);
    ++m_parseCount;
    return compiled;
}

bool CommandsRegistry::registerCommand(const QString &id, CommandHandler handler)
{
    if (id.isEmpty() || !handler || m_handlers.contains(id))
        return false; // 先到者为准（VSCode CommandsRegistry 同口径）
    m_handlers.insert(id, std::move(handler));
    return true;
}

bool CommandsRegistry::unregisterCommand(const QString &id) { return m_handlers.remove(id) > 0; }

bool CommandsRegistry::hasHandler(const QString &id) const { return m_handlers.contains(id); }

bool CommandsRegistry::executeById(const QString &id, const QVariantMap &args,
                                   nextpilot::plotscope::foundation::Result<QVariant> *out, QString *error) const
{
    const auto it = m_handlers.constFind(id);
    if (it == m_handlers.constEnd())
    {
        if (error)
            *error = QStringLiteral("命令未注册 handler: %1").arg(id);
        return false;
    }
    const nextpilot::plotscope::foundation::Result<QVariant> result = (*it)(args);
    if (out)
        *out = result;
    if (!result.ok() && error)
        *error = result.error().message;
    return result.ok();
}

QStringList CommandsRegistry::commandIds() const
{
    QStringList out;
    for (const CommandDescriptor &c : m_commands)
        out.append(c.id);
    for (auto it = m_handlers.constBegin(); it != m_handlers.constEnd(); ++it)
        if (!out.contains(it.key()))
            out.append(it.key());
    out.sort();
    return out;
}

bool CommandsRegistry::contains(const QString &id) const { return find(id) != nullptr; }

const CommandDescriptor *CommandsRegistry::find(const QString &id) const
{
    for (const CommandDescriptor &command : m_commands)
        if (command.id == id)
            return &command;
    return nullptr;
}

void CommandsRegistry::setContextValue(const QString &key, const QVariant &value)
{
    m_context.set(ContextKeyScope::Shell, key, value);
}

void CommandsRegistry::setContextValue(ContextKeyScope scope, const QString &key, const QVariant &value)
{
    m_context.set(scope, key, value);
}

QVariant CommandsRegistry::contextValue(const QString &key) const { return m_context.getValue(key); }

void CommandsRegistry::clearContext() { m_context.clearAll(); }

const ContextKeyExpr &CommandsRegistry::whenFor(const QString &id) const
{
    static const ContextKeyExpr alwaysTrue;
    const auto it = m_whenById.constFind(id);
    return it == m_whenById.constEnd() ? alwaysTrue : it.value();
}

bool CommandsRegistry::isAvailable(const QString &id, QString *reason) const
{
    const CommandDescriptor *command = find(id);
    if (!command)
    {
        if (reason)
            *reason = QStringLiteral("命令不存在: %1").arg(id);
        return false;
    }

    const ContextKeyExpr &when = whenFor(id);
    if (!when.evaluate(m_context))
    {
        if (reason)
            *reason = when.isValid() ? QStringLiteral("命令当前不可用: %1").arg(command->when)
                                     : QStringLiteral("when 表达式无效: %1").arg(command->when);
        return false;
    }

    if (command->disabledReason)
    {
        const QString dynamicReason = command->disabledReason();
        if (!dynamicReason.isEmpty())
        {
            if (reason)
                *reason = dynamicReason;
            return false;
        }
    }
    return true;
}

bool CommandsRegistry::execute(const QString &id, QString *error)
{
    if (!isAvailable(id, error))
        return false;

    // VSCode 口径：命令的可执行面就是它的 handler；没注册 handler 即不可执行。
    nextpilot::plotscope::foundation::Result<QVariant> out{QVariant()};
    return executeById(id, {}, &out, error);
}

ContextKeyExpr CommandsRegistry::whenExpr(const QString &source, QString *error)
{
    return compileCached(source, error);
}

} // namespace nextpilot::plotscope::command
