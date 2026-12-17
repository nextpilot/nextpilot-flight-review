// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViews_debugVisualization {

struct IVisualizationEffect;
class ManyRectVisualizer;
class ManyHorizontalOffsetRangeVisualizer;
class HtmlHorizontalOffsetRangeVisualizer;
class HtmlRectVisualizer;

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :10 interface IVisualizationEffect
struct IVisualizationEffect
{
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :14 function setVisualization
inline std::any setVisualization() { return {}; }

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :19 function debugLogRects
inline std::any debugLogRects() { return {}; }

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :32 function debugLogRect
inline std::any debugLogRect() { return {}; }

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :37 function debugLogHorizontalOffsetRange
inline std::any debugLogHorizontalOffsetRange() { return {}; }

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :42 function debugLogHorizontalOffsetRanges
inline std::any debugLogHorizontalOffsetRanges() { return {}; }

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :55 class ManyRectVisualizer
class ManyRectVisualizer
{
public:
    std::any rects;
    std::any elem;
    std::function<void()> dispose;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :76 class ManyHorizontalOffsetRangeVisualizer
class ManyHorizontalOffsetRangeVisualizer
{
public:
    std::any rects;
    std::any elem;
    std::function<void()> dispose;
    std::any rect;
    std::any name;
    std::any verticalOffset;
    std::any labelPosition;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :100 class HtmlHorizontalOffsetRangeVisualizer
class HtmlHorizontalOffsetRangeVisualizer
{
public:
    std::any rect;
    std::any elem;
    std::any name;
    std::any verticalOffset;
    std::any labelPosition;
    std::function<void()> dispose;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :202 class HtmlRectVisualizer
class HtmlRectVisualizer
{
public:
    std::any rect;
    std::any elem;
    QString name;
    std::function<void()> dispose;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/debugVisualization.ts :253 function debugView
inline std::any debugView() { return {}; }

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViews_debugVisualization
