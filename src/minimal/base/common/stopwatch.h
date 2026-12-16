#pragma once

// 对位 VSCode `src/vs/base/common/stopwatch.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`StopWatch`（stopwatch.ts:9-41）。
//
// 承载差异（如实标注）：基准 `stopwatch.ts:6-7` 取 `globalThis.performance.now`（高分辨率，
// 毫秒浮点），`highResolution === false` 时才回落到 `Date.now`（毫秒整数）。C++ 侧对应
// `std::chrono::steady_clock` 与 `std::chrono::system_clock`，两者都换算成毫秒 double，
// 与基准的毫秒数值语义一致；时钟起点不同（基准是进程启动相对值，这里是时钟原点），
// `elapsed()` 的差值语义不受影响。

#include <chrono>
#include <functional>
#include <optional>

namespace nextpilot::plotscope::base {

namespace stopwatchDetail {

// stopwatch.ts:7 `const performanceNow = globalThis.performance.now.bind(globalThis.performance)`
inline double performanceNow()
{
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration<double, std::milli>(now).count();
}

// stopwatch.ts:21 `Date.now`
inline double dateNow()
{
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration<double, std::milli>(now).count();
}

} // namespace stopwatchDetail

// stopwatch.ts:9 `export class StopWatch`
class StopWatch
{
private:
    double _startTime;
    double _stopTime;

    std::function<double()> _now;

public:
    // stopwatch.ts:16 `public static create(highResolution?: boolean): StopWatch`
    static StopWatch create(std::optional<bool> highResolution = std::nullopt) { return StopWatch(highResolution); }

    explicit StopWatch(std::optional<bool> highResolution = std::nullopt)
    {
        _now = (highResolution.has_value() && !highResolution.value()) ? stopwatchDetail::dateNow
                                                                       : stopwatchDetail::performanceNow;
        _startTime = _now();
        _stopTime = -1;
    }

    // stopwatch.ts:26 `public stop(): void`
    void stop() { _stopTime = _now(); }

    // stopwatch.ts:30 `public reset(): void`
    void reset()
    {
        _startTime = _now();
        _stopTime = -1;
    }

    // stopwatch.ts:35 `public elapsed(): number`
    double elapsed() const
    {
        if (_stopTime != -1)
        {
            return _stopTime - _startTime;
        }
        return _now() - _startTime;
    }
};

} // namespace nextpilot::plotscope::base
