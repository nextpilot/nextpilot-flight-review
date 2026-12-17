#pragma once

// 对位 VSCode `vs/platform/log/common/fileLog.ts:16 FileLogger`。
//
// 基准 `LogService`（logService.ts:10）是门面，内部持有一个 `ILogger` 并把 trace/debug/
// info/warn/error/flush 全部转发给它；真正落盘的是 `FileLogger`（fileLog.ts）：消息先进
// 内存 buffer，`flush()` 把 buffer 追加写入文件（ThrottledDelayer 只是节流，不改变语义）。
// `ILogger` / `NullLogger` 的声明面在 log.h（基准同在 log.ts）。
//
// 本仓对应实现：log.h 的 ILogger 抽象（门面接缝）+ FileLogger（真实落盘）。C++ 承载差异：
//   - 基准 FileLogger 用 ThrottledDelayer(100ms) 延迟刷；本仓同步 flush（语言差异，结果一致）。
//   - 基准 format 输出 `${timestamp} [${level}] ${message}\n`；本仓按同一格式落盘。

#include "base/common/lifecycle.h"
#include "platform/log/common/log.h"

#include <QDateTime>
#include <QHash>
#include <QString>

#include <memory>

namespace nextpilot::plotscope::log {

// 对位基准 fileLog.ts:13 FileLogger：把消息缓冲后追加写入一个文件，flush 真正落盘。
class FileLogger final : public ILogger
{
public:
    explicit FileLogger(QString filePath);
    ~FileLogger() override;

    void log(const QString &level, const QString &message) override;
    void flush() override;

    const QString &filePath() const { return m_filePath; }

    // 落盘缓冲条数（对位基准 FileLogger.buffer 的存在性判据）。测试与诊断用。
    int bufferedCount() const { return static_cast<int>(m_buffer.size()); }

private:
    QString m_filePath;
    QString m_buffer;
};

// 默认日志文件路径（对位 VSCode 把窗口日志写到 userData/logs）。C++ 承载：
// QStandardPaths::AppDataLocation + "/logs/plotscope.log"，可在测试中覆盖。
QString defaultLogFilePath();

// 对位基准 fileLog.ts:105 FileLoggerService extends AbstractLoggerService implements ILoggerService。
// 基准按 resource 懒创建 FileLogger（doCreateLogger），logLevel/logsHome/fileService 注入。
// 本仓无 ILoggerService/AbstractLoggerService/LogLevel 具名类型，以本类承载"按路径管理多个
// FileLogger 并统一 flush"的服务面；logLevel 用 QString 承载，logsHome 用 QString 目录。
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

    void log(const QString &resource, const QString &level, const QString &message)
    {
        loggerFor(resource)->log(level, message);
    }

    const QString &logLevel() const { return m_logLevel; }
    const QString &logsHome() const { return m_logsHome; }

private:
    QString m_logLevel;
    QString m_logsHome;
    QHash<QString, std::shared_ptr<ILogger>> m_loggers;
};

} // namespace nextpilot::plotscope::log
