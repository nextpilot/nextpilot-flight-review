#include "log/common/fileLog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>

namespace nextpilot::plotscope::log {

namespace {

// 对位基准 log.ts:60 `canLog(loggerLevel, messageLevel)`：
// loggerLevel !== Off && loggerLevel <= messageLevel。
bool canLog(LogLevel loggerLevel, LogLevel messageLevel)
{
    return loggerLevel != LogLevel::Off && loggerLevel <= messageLevel;
}

} // namespace

QString defaultLogFilePath()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty())
        base = QDir::tempPath();
    return QDir(base).filePath(QStringLiteral("logs/plotscope.log"));
}

FileLogger::FileLogger(QString filePath, LogLevel level) : m_filePath(std::move(filePath)), m_level(level) {}

FileLogger::~FileLogger()
{
    // 对位基准 FileLogger 生命周期结束前 delayer 会触发一次 flush；这里保证析构不丢缓冲。
    flush();
}

void FileLogger::setLevel(LogLevel level)
{
    // 对位基准 AbstractLogger.setLevel（log.ts:389）：级别变化时才 fire。
    if (m_level == level)
        return;
    m_level = level;
    m_onDidChangeLogLevel.fire(level);
}

void FileLogger::trace(const QString &message, const QString &)
{
    if (canLog(m_level, LogLevel::Trace))
        log(LogLevel::Trace, message);
}

void FileLogger::debug(const QString &message, const QString &)
{
    if (canLog(m_level, LogLevel::Debug))
        log(LogLevel::Debug, message);
}

void FileLogger::info(const QString &message, const QString &)
{
    if (canLog(m_level, LogLevel::Info))
        log(LogLevel::Info, message);
}

void FileLogger::warn(const QString &message, const QString &)
{
    if (canLog(m_level, LogLevel::Warning))
        log(LogLevel::Warning, message);
}

void FileLogger::error(const QString &message, const QString &)
{
    if (canLog(m_level, LogLevel::Error))
        log(LogLevel::Error, message);
}

void FileLogger::log(LogLevel level, const QString &message)
{
    // 对位基准 fileLog.ts:57-59 的格式：${timestamp} [${level}] ${message}\n。
    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"));
    m_buffer += ts;
    m_buffer += QStringLiteral(" [%1] ").arg(stringifyLogLevel(level));
    m_buffer += message;
    m_buffer += QLatin1Char('\n');
}

QString FileLogger::stringifyLogLevel(LogLevel level) const
{
    // 对位基准 fileLog.ts:93 `stringifyLogLevel`：Warning 落成 "warning"，Off 为空。
    switch (level)
    {
        case LogLevel::Trace: return QStringLiteral("trace");
        case LogLevel::Debug: return QStringLiteral("debug");
        case LogLevel::Info: return QStringLiteral("info");
        case LogLevel::Warning: return QStringLiteral("warning");
        case LogLevel::Error: return QStringLiteral("error");
        case LogLevel::Off: return QString();
    }
    return QString();
}

void FileLogger::flush()
{
    if (m_buffer.isEmpty())
        return; // 对位基准 fileLog.ts:35-37：buffer 为空直接返回。

    const QFileInfo fi(m_filePath);
    if (fi.absoluteDir().mkpath(fi.absolutePath()) == false && !fi.absoluteDir().exists())
        return; // 目录建不出来则放弃本次落盘（headless 下无写权限是合法降级）。

    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        return;
    QTextStream out(&file);
    out << m_buffer;
    out.flush();
    file.flush();
    m_buffer.clear();
}

} // namespace nextpilot::plotscope::log
