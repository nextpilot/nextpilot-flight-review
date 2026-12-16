#pragma once

// 对位 VSCode `src/vs/base/common/parsers.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`ValidationState`（parsers.ts:6-12）、`ValidationStatus`（parsers.ts:14-38）、
// `IProblemReporter`（parsers.ts:40-46）、`Parser`（parsers.ts:48-79）。
//
// 承载差异（如实标注）：
//   - 基准 `get state()` / `set state()` 是访问器对，且 setter 有「只升不降」的语义；C++ 用
//     `state()` 取值、`setState()` 赋值承载同一语义（不暴露可绕过的字段）。
//   - 基准 `IProblemReporter` 是结构化接口且带数据字段 `status`；C++ 用含纯虚方法与
//     `status()` 访问器的抽象类承载。
//   - 基准 `abstract class Parser` 直接用抽象类承载，`get problemReporter()` 同样改同名方法。

#include <QString>

#include <memory>
#include <utility>

namespace nextpilot::plotscope::base {

// parsers.ts:6 `export const enum ValidationState`
enum class ValidationState : int
{
    OK = 0,
    Info = 1,
    Warning = 2,
    Error = 3,
    Fatal = 4,
};

// parsers.ts:14 `export class ValidationStatus`
class ValidationStatus
{
private:
    ValidationState _state;

public:
    ValidationStatus() : _state(ValidationState::OK) {}

    // parsers.ts:21 `public get state(): ValidationState`
    ValidationState state() const { return _state; }

    // parsers.ts:25 `public set state(value: ValidationState)`——只允许升级，不允许降级。
    void setState(ValidationState value)
    {
        if (static_cast<int>(value) > static_cast<int>(_state))
        {
            _state = value;
        }
    }

    // parsers.ts:31 `public isOK(): boolean`
    bool isOK() const { return _state == ValidationState::OK; }

    // parsers.ts:35 `public isFatal(): boolean`
    bool isFatal() const { return _state == ValidationState::Fatal; }
};

// parsers.ts:40 `export interface IProblemReporter`
class IProblemReporter
{
public:
    virtual ~IProblemReporter() = default;

    virtual void info(const QString &message) = 0;
    virtual void warn(const QString &message) = 0;
    virtual void error(const QString &message) = 0;
    virtual void fatal(const QString &message) = 0;

    // parsers.ts:45 `status: ValidationStatus`
    virtual ValidationStatus &status() = 0;
};

// parsers.ts:48 `export abstract class Parser`
class Parser
{
private:
    std::shared_ptr<IProblemReporter> _problemReporter;

public:
    explicit Parser(std::shared_ptr<IProblemReporter> problemReporter) : _problemReporter(std::move(problemReporter)) {}

    virtual ~Parser() = default;

    // parsers.ts:56 `public reset(): void`
    virtual void reset() { _problemReporter->status().setState(ValidationState::OK); }

    // parsers.ts:60 `public get problemReporter(): IProblemReporter`
    std::shared_ptr<IProblemReporter> problemReporter() const { return _problemReporter; }

    // parsers.ts:64 `public info(message: string): void`
    void info(const QString &message) { _problemReporter->info(message); }

    // parsers.ts:68 `public warn(message: string): void`
    void warn(const QString &message) { _problemReporter->warn(message); }

    // parsers.ts:72 `public error(message: string): void`
    void error(const QString &message) { _problemReporter->error(message); }

    // parsers.ts:76 `public fatal(message: string): void`
    void fatal(const QString &message) { _problemReporter->fatal(message); }
};

} // namespace nextpilot::plotscope::base
