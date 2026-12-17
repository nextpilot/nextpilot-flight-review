// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/contentHoverRendered.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_contentHoverRendered {

class RenderedContentHover;
struct IRenderedContentHoverPart;
struct IRenderedContentStatusBar;
class RenderedStatusBar;
class RenderedContentHoverParts;

// 对位 hover/browser/contentHoverRendered.ts :29 class RenderedContentHover
class RenderedContentHover
{
public:
    std::any closestMouseDistance;
    std::any initialMousePosX;
    std::any initialMousePosY;
    std::any showAtPosition;
    std::any showAtSecondaryPosition;
    bool shouldFocus;
    std::any source;
    bool shouldAppearBeforeContent;
    std::any renderedHoverParts;
    std::any editor;
    std::any hoverResult;
    std::any participants;
    std::any context;
    std::any type;
    std::any participant;
    std::any hoverPart;
    std::any hoverElement;
    std::vector<std::any> actions;
    std::any description;
    std::any className;
    std::vector<std::any> renderedParts;
    std::any fragment;
    std::any markdownHoverParticipant;
    std::any colorHoverParticipant;
    std::any focusedHoverPartIndex;
    std::any hoverParts;
    std::any range;
    std::any options;
};

// 对位 hover/browser/contentHoverRendered.ts :166 interface IRenderedContentHoverPart
struct IRenderedContentHoverPart
{
    std::any type;
    std::any participant;
    std::any hoverPart;
    std::any hoverElement;
};

// 对位 hover/browser/contentHoverRendered.ts :185 interface IRenderedContentStatusBar
struct IRenderedContentStatusBar
{
    std::any type;
    std::any hoverElement;
    std::vector<std::any> actions;
};

// 对位 hover/browser/contentHoverRendered.ts :202 class RenderedStatusBar
class RenderedStatusBar
{
public:
    // 行为由对位基准承载
};

// 对位 hover/browser/contentHoverRendered.ts :221 class RenderedContentHoverParts
class RenderedContentHoverParts
{
public:
    std::any description;
    std::any className;
    std::vector<std::any> renderedParts;
    std::any fragment;
    std::any context;
    std::any markdownHoverParticipant;
    std::any colorHoverParticipant;
    std::any focusedHoverPartIndex;
    std::any editor;
    std::any participants;
    std::any hoverParts;
    std::any range;
    std::any options;
    std::any type;
    std::any hoverPart;
    std::any hoverElement;
    std::any actions;
    std::any participant;
};

} // namespace nextpilot::plotscope::editor::hover_browser_contentHoverRendered
