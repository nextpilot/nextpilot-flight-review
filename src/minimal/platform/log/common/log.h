#pragma once

// 对位 VSCode `vs/platform/log/common/log.ts`：日志的公共声明面。
//
// 基准把 `LogLevel`、`LoggerGroup`、`ILoggerResource`、`ILogger`、`ILogService`、`NullLogger`
// 都声明在 log.ts（:32 / :228 / :285 / :43 / :233 / :869），fileLog.ts 与 logService.ts
// 只放各自的实现类。本仓同一分层：本文件承载这些名字，fileLog.h 承载 FileLogger 家族，
// logService.h 承载门面。
//
// C++ 承载差异：
//   - 基准 ILogger extends IDisposable；本仓用虚析构 + 显式 flush()，不强制 Disposable。
//   - 基准 `trace(message, ...args)` 的可变参数由附加的 `source` 参数承载：本仓输出面板
//     按来源分栏，级别方法据此把来源一起写进消息流。
//   - 基准 LoggerGroup 是 type 别名（两个只读字段）；C++ 用同名 struct 承载。
//   - 基准 ILoggerResource 的 logLevel 可选；C++ 用 std::optional<LogLevel> 同义承载。

#include "base/common/event.h"
#include "base/common/uri.h"

#include <QString>

#include <optional>

namespace nextpilot::plotscope::log {

// 对位基准 log.ts:32 `LogLevel`（const enum）：数值越大越严重；Off 关闭日志。
// 用于日志门面的级别阈值判定（canLog，log.ts:60）。
enum class LogLevel
{
    Off = 0,
    Trace,
    Debug,
    Info,
    Warning,
    Error,
};

// 对位基准 log.ts:228 `LoggerGroup`（type 别名）：logger 分组描述，两个只读字段 id / name。
struct LoggerGroup
{
    QString id;
    QString name;
};

// 对位基准 log.ts:285 `ILoggerResource`：已注册 logger 的描述面。
// 字段与基准逐名对位（resource / id 必填，其余可选）。
struct ILoggerResource
{
    foundation::URI resource;
    QString id;
    std::optional<QString> name;
    std::optional<LogLevel> logLevel;
    std::optional<bool> hidden;
    std::optional<QString> when;
    std::optional<QString> extensionId;
    std::optional<LoggerGroup> group;
};

// 对位基准 log.ts:43 `ILogger`：级别阈值 + 五个级别 + flush。
class ILogger
{
public:
    virtual ~ILogger() = default;

    virtual foundation::Event<LogLevel> onDidChangeLogLevel() = 0;

    virtual LogLevel getLevel() const = 0;
    virtual void setLevel(LogLevel level) = 0;

    virtual void trace(const QString &message, const QString &source = QStringLiteral("log")) = 0;
    virtual void debug(const QString &message, const QString &source = QStringLiteral("log")) = 0;
    virtual void info(const QString &message, const QString &source = QStringLiteral("log")) = 0;
    virtual void warn(const QString &message, const QString &source = QStringLiteral("log")) = 0;
    virtual void error(const QString &message, const QString &source = QStringLiteral("log")) = 0;

    // 对位基准 ILogger.flush()：把缓冲刷到持久化目标。可同步。
    virtual void flush() = 0;
};

// 对位基准 log.ts:233 `ILogService extends ILogger`：服务接口只多一个服务标识，
// 方法面即 ILogger；标识由 logService.h 的 Extensions::LogService 承载。
class ILogService : public ILogger
{
public:
    ~ILogService() override = default;
};

// 对位基准 log.ts:869 `NullLogger`：按级别判定后丢弃，用于不需要落盘的承载（如纯内存测试）。
class NullLogger final : public ILogger
{
public:
    foundation::Event<LogLevel> onDidChangeLogLevel() override { return m_onDidChangeLogLevel.event(); }

    LogLevel getLevel() const override { return m_level; }
    void setLevel(LogLevel level) override
    {
        if (m_level == level)
            return;
        m_level = level;
        m_onDidChangeLogLevel.fire(level);
    }

    void trace(const QString &, const QString &) override {}
    void debug(const QString &, const QString &) override {}
    void info(const QString &, const QString &) override {}
    void warn(const QString &, const QString &) override {}
    void error(const QString &, const QString &) override {}

    void flush() override {}

private:
    LogLevel m_level = LogLevel::Info;
    foundation::Emitter<LogLevel> m_onDidChangeLogLevel;
};

} // namespace nextpilot::plotscope::log
