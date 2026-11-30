
#include "commands/CommandService.h"

namespace nextpilot::plotscope::commands {
using nextpilot::plotscope::foundation::Result;

void CommandService::registerCommand(const QString &id, Handler h)
{
    // 先到者为准由 CommandsRegistry 保证；这里只做门面转发。
    m_registry.registerCommand(id, std::move(h));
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

void CommandService::unregisterCommand(const QString &id) { m_registry.unregisterCommand(id); }

QStringList CommandService::commandIds() const
{
    QStringList out = m_registry.commandIds();
    out.sort();
    return out;
}

} // namespace nextpilot::plotscope::commands
