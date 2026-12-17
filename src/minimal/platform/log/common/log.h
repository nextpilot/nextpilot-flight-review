#pragma once

// 对位 VSCode `vs/platform/log/common/log.ts`：日志的公共声明面。
//
// 基准把 `LogLevel`、`LoggerGroup`、`ILoggerResource`、`ILogger`、`NullLogger` 都声明在
// log.ts（:32 / :228 / :285 / :43 / :869），fileLog.ts 与 logService.ts 只放各自的实现类。
// 本仓同一分层：本文件承载这五个名字，fileLog.h 承载 FileLogger 家族，logService.h 承载门面。
//
// C++ 承载差异：
//   - 基准 ILogger extends IDisposable；本仓用虚析构 + 显式 flush()，不强制 Disposable
//     （门面与 logger 同生命周期，由 LogService 独占持有）。
//   - 基准 LoggerGroup 是 type 别名（两个只读字段）；C++ 用同名 struct 承载。
//   - 基准 ILoggerResource 的 logLevel 可选；C++ 用 std::optional<LogLevel> 同义承载。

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

// 对位基准 log.ts:43 `ILogger`：日志落盘接缝，门面只依赖此接口。
class ILogger
{
public:
    virtual ~ILogger() = default;

    // 对位基准 ILogger.log(level, message)：写一条（级别 + 文本）到缓冲。
    virtual void log(const QString &level, const QString &message) = 0;

    // 对位基准 ILogger.flush()：把缓冲刷到持久化目标。可同步。
    virtual void flush() = 0;
};

// 对位基准 log.ts:869 `NullLogger`：空实现，用于不需要落盘的承载（如纯内存测试）。
class NullLogger final : public ILogger
{
public:
    void log(const QString &, const QString &) override {}
    void flush() override {}
};

} // namespace nextpilot::plotscope::log
