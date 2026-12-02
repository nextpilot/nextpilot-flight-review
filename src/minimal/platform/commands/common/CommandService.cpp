
#include "platform/commands/common/CommandService.h"

namespace nextpilot::plotscope::commands {
using nextpilot::plotscope::foundation::Result;

bool CommandService::registerCommand(const QString &id, CommandHandler h)
{
    // 先到者为准由 CommandsRegistry 保证；这里只做门面转发。
    return m_registry.registerCommand(id, std::move(h));
}

Result<QVariant> CommandService::executeCommand(const QString &id, const QVariantMap &args)
{
    if (id.isEmpty())
        return nextpilot::plotscope::foundation::fail(QStringLiteral("E_NO_COMMAND"), QStringLiteral("空命令 id"));
    Result<QVariant> out{QVariant()};
    QString error;
    if (!m_registry.executeById(id, args, &out, &error))
    {
        if (out.error().code.isEmpty())
            return nextpilot::plotscope::foundation::fail(QStringLiteral("E_NO_COMMAND"), error);
        return out;
    }
    return out;
}

bool CommandService::unregisterCommand(const QString &id) { return m_registry.unregisterCommand(id); }

bool CommandService::addCommandMetadata(const CommandMetadata &metadata)
{
    return m_registry.addCommandMetadata(metadata);
}

int CommandService::removeCommandMetadata(const QString &owner) { return m_registry.removeCommandMetadata(owner); }

const CommandMetadata *CommandService::getCommandMetadata(const QString &id) const
{
    return m_registry.getCommandMetadata(id);
}

QList<CommandMetadata> CommandService::commandMetadata() const { return m_registry.commandMetadata(); }

QStringList CommandService::commandIds() const
{
    QStringList out = m_registry.commandIds();
    out.sort();
    return out;
}

} // namespace nextpilot::plotscope::commands
