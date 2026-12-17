// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/utils/flexBoxLayout.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_utils_flexBoxLayout {

struct IFlexBoxPartGrowthRule;
struct IFlexBoxPartExtensionRule;

// 对位 inlineCompletions/browser/view/inlineEdits/utils/flexBoxLayout.ts :6 interface IFlexBoxPartGrowthRule
struct IFlexBoxPartGrowthRule
{
    std::optional<double> min;
    std::optional<std::vector<std::any>> rules;
};

// 对位 inlineCompletions/browser/view/inlineEdits/utils/flexBoxLayout.ts :11 interface IFlexBoxPartExtensionRule
struct IFlexBoxPartExtensionRule
{
    std::optional<double> max;
    std::optional<double> priority;
    std::optional<double> share;
};

// 对位 inlineCompletions/browser/view/inlineEdits/utils/flexBoxLayout.ts :27 function distributeFlexBoxLayout
inline std::any distributeFlexBoxLayout() { return {}; }

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_utils_flexBoxLayout
