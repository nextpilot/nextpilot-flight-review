// 本文件对位 VSCode 1.148.0 src/vs/editor/common/tokenizationTextModelPart.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokenizationTextModelPart {

// 对位 tokenizationTextModelPart.ts :99 const enum BackgroundTokenizationState
enum class BackgroundTokenizationState
{
    InProgress = 1,
    Completed = 2,
};

struct ITokenizationTextModelPart;

// 对位 tokenizationTextModelPart.ts :14 interface ITokenizationTextModelPart
struct ITokenizationTextModelPart
{
    bool hasTokens;
    std::any backgroundTokenizationState;
};

} // namespace nextpilot::plotscope::editor::tokenizationTextModelPart
