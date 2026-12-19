#pragma once

// 对位 VSCode `vs/platform/log/common/fileLog.ts:16 FileLogger`。
//
// 基准 `LogService`（logService.ts:10）是门面，内部持有一个 `ILogger` 并把 trace/debug/
// info/warn/error/flush 全部转发给它；真正落盘的是 `FileLogger`（fileLog.ts）：消息先进
// 内存 buffer，`flush()` 把 buffer 追加写入文件（ThrottledDelayer 只是节流，不改变语义）。
// `ILogger` / `ILogService` / `NullLogger` 的声明面在 log.h（基准同在 log.ts）。
//
// C++ 承载差异：
//   - 基准 FileLogger 用 ThrottledDelayer(100ms) 延迟刷；本仓同步 flush（语言差异，结果一致）。
//   - 基准 format 输出 `${timestamp} [${level}] ${message}\n`；本仓按同一格式落盘。

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "platform/log/common/log.h"

#include <QDateTime>
#include <QHash>
#include <QString>

#include <memory>

namespace nextpilot::plotscope::log {

// 对位基准 fileLog.ts:16 FileLogger：把消息缓冲后追加写入一个文件，flush 真正落盘。
class FileLogger final : public ILogger
{
public:
    explicit FileLogger(QString filePath, LogLevel level = LogLevel::Info);
    ~FileLogger() override;

    foundation::Event<LogLevel> onDidChangeLogLevel() override { return m_onDidChangeLogLevel.event(); }

    LogLevel getLevel() const override { return m_level; }
    void setLevel(LogLevel level) override;

    void trace(const QString &message, const QString &source = QStringLiteral("log")) override;
    void debug(const QString &message, const QString &source = QStringLiteral("log")) override;
    void info(const QString &message, const QString &source = QStringLiteral("log")) override;
    void warn(const QString &message, const QString &source = QStringLiteral("log")) override;
    void error(const QString &message, const QString &source = QStringLiteral("log")) override;

    void flush() override;

    const QString &filePath() const { return m_filePath; }

    // 落盘缓冲条数（对位基准 FileLogger.buffer 的存在性判据）。测试与诊断用。
    int bufferedCount() const { return static_cast<int>(m_buffer.size()); }

private:
    // 对位基准 fileLog.ts:57 `protected log(level, message)`：按级别格式化后进缓冲。
    void log(LogLevel level, const QString &message);

    // 对位基准 fileLog.ts:93 `stringifyLogLevel(level)`。
    QString stringifyLogLevel(LogLevel level) const;

    QString m_filePath;
    QString m_buffer;
    LogLevel m_level = LogLevel::Info;
    foundation::Emitter<LogLevel> m_onDidChangeLogLevel;
};

// 默认日志文件路径（对位 VSCode 把窗口日志写到 userData/logs）。C++ 承载：
// QStandardPaths::AppDataLocation + "/logs/plotscope.log"，可在测试中覆盖。
QString defaultLogFilePath();

// 对位基准 fileLog.ts:105 FileLoggerService extends AbstractLoggerService implements ILoggerService。
// 基准按 resource 懒创建 FileLogger（doCreateLogger），logLevel/logsHome/fileService 注入。
// 本仓以本类承载"按路径管理多个 FileLogger 并统一 flush"的服务面；logLevel 用 QString 承载，
// logsHome 用 QString 目录。
class FileLoggerService
{
public:
    FileLoggerService(QString logLevel, QString logsHome)
        : m_logLevel(std::move(logLevel)), m_logsHome(std::move(logsHome))
    {
    }

    // 对位基准 doCreateLogger(resource, logLevel, options)：按资源路径取/建 logger。
    ILogger *loggerFor(const QString &resource)
    {
        auto it = m_loggers.constFind(resource);
        if (it != m_loggers.constEnd())
            return it.value().get();
        auto logger = std::make_shared<FileLogger>(resource);
        ILogger *raw = logger.get();
        m_loggers.insert(resource, std::move(logger));
        return raw;
    }

    // 对位基准 ILoggerService.flush()：刷所有 logger。
    void flush()
    {
        for (auto &logger : m_loggers)
            logger->flush();
    }

    const QString &logLevel() const { return m_logLevel; }
    const QString &logsHome() const { return m_logsHome; }

private:
    QString m_logLevel;
    QString m_logsHome;
    QHash<QString, std::shared_ptr<ILogger>> m_loggers;
};

} // namespace nextpilot::plotscope::log
