#include "log/common/logService.h"

#include "log/common/fileLog.h"

#include <QDateTime>

namespace nextpilot::plotscope::log {

LogService::LogService() : m_logger(std::make_shared<FileLogger>(defaultLogFilePath())) {}

std::shared_ptr<ILogger> LogService::setLogger(std::shared_ptr<ILogger> logger)
{
    auto old = m_logger;
    m_logger = std::move(logger); // 允许注入空指针（对位 NullLogger 的无落盘承载）。
    return old;
}

void LogService::flush()
{
    // 对位基准 logService.ts:55 `this.logger.flush()`。
    if (m_logger)
        m_logger->flush();
}

void LogService::setLevel(LogLevel level)
{
    // 对位基准 setLevel（log.ts:389）：级别变化时才 fire。
    if (m_level == level)
        return;
    m_level = level;
    m_onDidChangeLogLevel.fire(level);
    // 对位基准 logService.ts:26-28：门面把级别一并下发给底层 logger。
    if (m_logger)
        m_logger->setLevel(level);
}

QString levelName(LogLevel level)
{
    switch (level)
    {
        case LogLevel::Off: return QStringLiteral("off");
        case LogLevel::Trace: return QStringLiteral("trace");
        case LogLevel::Debug: return QStringLiteral("debug");
        case LogLevel::Info: return QStringLiteral("info");
        case LogLevel::Warning: return QStringLiteral("warn");
        case LogLevel::Error: return QStringLiteral("error");
    }
    return QStringLiteral("info");
}

LogLevel levelFromName(const QString &name)
{
    if (name.compare(QStringLiteral("off"), Qt::CaseInsensitive) == 0)
        return LogLevel::Off;
    if (name.compare(QStringLiteral("trace"), Qt::CaseInsensitive) == 0)
        return LogLevel::Trace;
    if (name.compare(QStringLiteral("debug"), Qt::CaseInsensitive) == 0)
        return LogLevel::Debug;
    if (name.compare(QStringLiteral("warn"), Qt::CaseInsensitive) == 0 ||
        name.compare(QStringLiteral("warning"), Qt::CaseInsensitive) == 0)
        return LogLevel::Warning;
    if (name.compare(QStringLiteral("error"), Qt::CaseInsensitive) == 0)
        return LogLevel::Error;
    return LogLevel::Info;
}

bool LogService::canLog(LogLevel messageLevel) const
{
    // 对位基准 canLog（vs/platform/log/common/log.ts:60）：
    // loggerLevel !== Off && loggerLevel <= messageLevel。
    return m_level != LogLevel::Off && m_level <= messageLevel;
}

void LogService::trace(const QString &text, const QString &source)
{
    if (canLog(LogLevel::Trace))
        append(levelName(LogLevel::Trace), source, text);
}

void LogService::debug(const QString &text, const QString &source)
{
    if (canLog(LogLevel::Debug))
        append(levelName(LogLevel::Debug), source, text);
}

void LogService::info(const QString &text, const QString &source)
{
    if (canLog(LogLevel::Info))
        append(levelName(LogLevel::Info), source, text);
}

void LogService::warn(const QString &text, const QString &source)
{
    if (canLog(LogLevel::Warning))
        append(levelName(LogLevel::Warning), source, text);
}

void LogService::error(const QString &text, const QString &source)
{
    if (canLog(LogLevel::Error))
        append(levelName(LogLevel::Error), source, text);
}

void LogService::append(const Message &message)
{
    m_messages.append(message);
    // 环形缓冲：只丢最旧的，保证最后一个消息一定在（脚本报错不能被后续输出挤出）。
    while (m_messages.size() > kMaxMessages)
        m_messages.removeFirst();
    // 对位基准：门面 append 后底层 ILogger 也会收到同一条（logService.ts 转发给
    // this.logger.*）。本仓把 Message 交给 FileLogger 缓冲，flush() 时真正落盘。
    if (!m_logger)
        return;
    const QString text = QStringLiteral("[%1] %2%3")
                             .arg(message.source, message.text,
                                  message.locator.isEmpty() ? QString() : QStringLiteral(" @") + message.locator);
    // 对位基准 logService.ts:34-52：门面按级别把同一条转发给底层 logger。
    switch (levelFromName(message.level))
    {
        case LogLevel::Off: return;
        case LogLevel::Trace: m_logger->trace(text, message.source); return;
        case LogLevel::Debug: m_logger->debug(text, message.source); return;
        case LogLevel::Info: m_logger->info(text, message.source); return;
        case LogLevel::Warning: m_logger->warn(text, message.source); return;
        case LogLevel::Error: m_logger->error(text, message.source); return;
    }
}

void LogService::append(const QString &level, const QString &source, const QString &text, const QString &locator)
{
    Message m;
    m.level = level;
    m.source = source;
    m.text = text;
    m.locator = locator;
    m.ts = QDateTime::currentMSecsSinceEpoch();
    append(m);
}

QVector<Message> LogService::filtered(const QStringList &levels) const
{
    if (levels.isEmpty())
        return m_messages;
    QVector<Message> out;
    out.reserve(m_messages.size());
    for (const Message &m : m_messages)
        if (levels.contains(m.level))
            out.append(m);
    return out;
}

} // namespace nextpilot::plotscope::log
