// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/linesDiffWithFallback.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::linesDiffWithFallback {

struct ILinesDiffWithFallback;

// 对位 linesDiffWithFallback.ts :13 interface ILinesDiffWithFallback
struct ILinesDiffWithFallback
{
    std::any result;
    std::any validity;
    std::any fallback;
};

// 对位 linesDiffWithFallback.ts :19 type LinesDiffWithFallbackComputer
using LinesDiffWithFallbackComputer = std::function<void()>;

} // namespace nextpilot::plotscope::editor::linesDiffWithFallback
