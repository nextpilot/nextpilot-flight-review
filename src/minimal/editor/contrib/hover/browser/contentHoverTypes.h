// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/contentHoverTypes.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_contentHoverTypes {

class ContentHoverResult;
class FilteredContentHoverResult;

// 对位 hover/browser/contentHoverTypes.ts :9 class ContentHoverResult
class ContentHoverResult
{
public:
    std::any hoverParts;
    std::any isComplete;
    std::any options;
};

// 对位 hover/browser/contentHoverTypes.ts :26 class FilteredContentHoverResult
class FilteredContentHoverResult
{
public:
    std::any original;
    std::any messages;
    std::any isComplete;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::hover_browser_contentHoverTypes
