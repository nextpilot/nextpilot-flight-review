// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/hoverAccessibleViews.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_hoverAccessibleViews {

class HoverAccessibleView;
class HoverAccessibilityHelp;
class BaseHoverAccessibleViewProvider;
class HoverAccessibilityHelpProvider;
class HoverAccessibleViewProvider;
class ExtHoverAccessibleView;

// 对位 hover/browser/hoverAccessibleViews.ts :30 class HoverAccessibleView
class HoverAccessibleView
{
public:
    // 行为由对位基准承载
};

// 对位 hover/browser/hoverAccessibleViews.ts :52 class HoverAccessibilityHelp
class HoverAccessibilityHelp
{
public:
    // 行为由对位基准承载
};

// 对位 hover/browser/hoverAccessibleViews.ts :73 class BaseHoverAccessibleViewProvider
class BaseHoverAccessibleViewProvider
{
public:
    std::any onDidChangeContent;
    std::any focusedHoverPartIndex;
};

// 对位 hover/browser/hoverAccessibleViews.ts :164 class HoverAccessibilityHelpProvider
class HoverAccessibilityHelpProvider
{
public:
    std::any options;
};

// 对位 hover/browser/hoverAccessibleViews.ts :177 class HoverAccessibleViewProvider
class HoverAccessibleViewProvider
{
public:
    std::any options;
    std::any keybindingService;
    std::any editor;
    std::any hoverController;
};

// 对位 hover/browser/hoverAccessibleViews.ts :231 class ExtHoverAccessibleView
class ExtHoverAccessibleView
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::hover_browser_hoverAccessibleViews
