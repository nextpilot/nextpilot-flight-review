// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/view/viewOverlays.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::view_viewOverlays {

class ViewOverlays;
class ViewOverlayLine;
class ContentViewOverlays;
class MarginViewOverlays;

// 对位 view/viewOverlays.ts :18 class ViewOverlays
class ViewOverlays
{
public:
    std::any visibleLines;
    std::any domNode;
    std::vector<std::any> dynamicOverlays;
    std::any isFocused;
    std::function<void()> createLine;
    std::any renderedContent;
    double contentWidth;
    double contentLeft;
};

// 对位 view/viewOverlays.ts :133 class ViewOverlayLine
class ViewOverlayLine
{
public:
    std::vector<std::any> dynamicOverlays;
    std::any domNode;
    std::any renderedContent;
    double contentWidth;
    double contentLeft;
};

// 对位 view/viewOverlays.ts :199 class ContentViewOverlays
class ContentViewOverlays
{
public:
    double contentWidth;
    double contentLeft;
};

// 对位 view/viewOverlays.ts :233 class MarginViewOverlays
class MarginViewOverlays
{
public:
    double contentLeft;
};

} // namespace nextpilot::plotscope::editor::view_viewOverlays
