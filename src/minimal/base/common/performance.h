#pragma once

// 对位 VSCode `src/vs/base/common/performance.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `mark`（performance.ts:133）、`clearMarks`（:138）、`PerformanceMark`（:143）、
// `getMarks`（:148）。
//
// 语言映射：
//   - 基准在浏览器/Node 环境探测后分别落到原生 `performance` 或 `_definePolyfillMarks` 的
//     `mark/clearMarks/getMarks` 三元组；本仓宿主是 Qt 进程，没有可探测的 `performance`
//     全局，直接承载 polyfill 形态（`_data` 成对存放 `name, startTime`，首项为 timeOrigin）。
//   - 基准 `mark(name, markOptions?: { startTime?: number })` 的内联对象参数落成
//     `std::optional<int> startTime`，默认值语义与基准 `markOptions?.startTime ?? Date.now()` 一致。
//   - `clearMarks(name?: string)` 的 `undefined` 用 `std::optional` 空态承载。

#include <QDateTime>
#include <QString>

#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

struct PerformanceMark
{
    const QString name;
    const int startTime;
};

namespace {

inline std::vector<std::pair<QString, int>> &_performanceData()
{
    static std::vector<std::pair<QString, int>> data;
    return data;
}

} // namespace

inline void mark(const QString &name, std::optional<int> startTime = std::nullopt)
{
    _performanceData().emplace_back(name, startTime.value_or(static_cast<int>(QDateTime::currentMSecsSinceEpoch())));
}

/**
 * Clears performance marks. If a name is given, only marks with that exact
 * name are removed. If no name is given, all marks are removed.
 */
inline void clearMarks(std::optional<QString> name = std::nullopt)
{
    auto &data = _performanceData();
    if (!name.has_value())
    {
        const bool hasTimeOrigin = data.size() >= 1 && data.front().first == QStringLiteral("code/timeOrigin");
        const std::optional<int> timeOriginValue =
            hasTimeOrigin ? std::optional<int>(data.front().second) : std::nullopt;
        data.clear();
        if (hasTimeOrigin)
        {
            data.emplace_back(QStringLiteral("code/timeOrigin"), *timeOriginValue);
        }
    }
    else
    {
        for (auto it = data.end(); it != data.begin();)
        {
            --it;
            if (it->first == *name)
            {
                it = data.erase(it);
            }
        }
    }
}

/**
 * Returns all marks, sorted by `startTime`.
 */
inline std::vector<PerformanceMark> getMarks()
{
    std::vector<PerformanceMark> result;
    result.reserve(_performanceData().size());
    for (const auto &entry : _performanceData())
    {
        result.push_back(PerformanceMark{entry.first, entry.second});
    }
    return result;
}

} // namespace nextpilot::plotscope::base
