#include "log/common/logService.h"

#include "log/common/fileLog.h"

#include <QDateTime>

namespace nextpilot::plotscope::log {

namespace {

// 事件撤销句柄（复用 IconRegistry 建立的模式，对位基准 IDisposable）。
class SubscriptionHandle final : public base::IDisposable
{
public:
    SubscriptionHandle(std::size_t key, std::function<void(std::size_t)> onDispose)
        : m_key(key), m_onDispose(std::move(onDispose))
    {
    }

    void dispose() override
    {
        if (!m_onDispose)
            return;
        auto fn = std::move(m_onDispose);
        m_onDispose = nullptr;
        fn(m_key);
    }

private:
    std::size_t m_key;
    std::function<void(std::size_t)> m_onDispose;
};

} // namespace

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
    for (auto &entry : m_listeners)
        if (entry.second)
            entry.second(level);
}

std::unique_ptr<base::IDisposable> LogService::onDidChangeLogLevel(std::function<void(LogLevel)> listener)
{
    const std::size_t key = m_nextListenerId++;
    m_listeners.emplace_back(key, std::move(listener));
    return std::make_unique<SubscriptionHandle>(key, [this](std::size_t k) {
        for (auto it = m_listeners.begin(); it != m_listeners.end(); ++it)
        {
            if (it->first == k)
            {
                m_listeners.erase(it);
                return;
            }
        }
    });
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
    if (m_logger)
        m_logger->log(message.level,
                      QStringLiteral("[%1] %2%3")
                          .arg(message.source, message.text,
                               message.locator.isEmpty() ? QString() : QStringLiteral(" @") + message.locator));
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
