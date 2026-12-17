// 本文件对位 VSCode 1.148.0 src/vs/editor/common/tokens/common.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_common {

class RateLimiter;

// 对位 tokens/common.ts :6 class RateLimiter
class RateLimiter
{
public:
    double lastRun;
    double minimumTimeBetweenRuns;
};

} // namespace nextpilot::plotscope::editor::tokens_common
