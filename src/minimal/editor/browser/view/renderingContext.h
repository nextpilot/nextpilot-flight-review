// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/view/renderingContext.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::view_renderingContext {

struct IViewLines;
class RestrictedRenderingContext;
class RenderingContext;
class LineVisibleRanges;
class HorizontalRange;
class FloatHorizontalRange;
class HorizontalPosition;
class VisibleRanges;

// 对位 view/renderingContext.ts :12 interface IViewLines
struct IViewLines
{
};

// 对位 view/renderingContext.ts :17 class RestrictedRenderingContext
class RestrictedRenderingContext
{
public:
    std::any restrictedRenderingContextBrand;
    std::any viewportData;
    double scrollWidth;
    double scrollHeight;
    std::any visibleRange;
    double bigNumbersDelta;
    double scrollTop;
    double scrollLeft;
    double viewportWidth;
    double viewportHeight;
    std::any viewLayout;
};

// 对位 view/renderingContext.ts :75 class RenderingContext
class RenderingContext
{
public:
    std::any renderingContextBrand;
    std::any viewLines;
    std::optional<std::any> viewLinesGpu;
};

// 对位 view/renderingContext.ts :107 class LineVisibleRanges
class LineVisibleRanges
{
public:
    std::any outsideRenderedLine;
    std::any lineNumber;
    std::any ranges;
    std::any continuesOnNextLine;
};

// 对位 view/renderingContext.ts :151 class HorizontalRange
class HorizontalRange
{
public:
    std::any horizontalRangeBrand;
    double left;
    double width;
};

// 对位 view/renderingContext.ts :176 class FloatHorizontalRange
class FloatHorizontalRange
{
public:
    std::any floatHorizontalRangeBrand;
    double left;
    double width;
};

// 对位 view/renderingContext.ts :196 class HorizontalPosition
class HorizontalPosition
{
public:
    bool outsideRenderedLine;
    double left;
    double originalLeft;
};

// 对位 view/renderingContext.ts :211 class VisibleRanges
class VisibleRanges
{
public:
    std::any outsideRenderedLine;
    std::vector<std::any> ranges;
};

} // namespace nextpilot::plotscope::editor::view_renderingContext
