// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistnaceWidgetPlacement.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::
    inlineCompletions_browser_view_inlineEdits_inlineEditsViews_longDistanceHint_longDistnaceWidgetPlacement {

struct WidgetLayoutConstants;
struct WidgetOutline;
struct ContinuousLineSizes;
class WidgetPlacementContext;

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistnaceWidgetPlacement.ts :16 interface WidgetLayoutConstants
struct WidgetLayoutConstants
{
    double previewEditorMargin;
    double widgetPadding;
    double widgetBorder;
    double lowerBarHeight;
    double minWidgetWidth;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistnaceWidgetPlacement.ts :26 interface WidgetOutline
struct WidgetOutline
{
    std::any horizontalWidgetRange;
    std::any verticalWidgetRange;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistnaceWidgetPlacement.ts :34 interface ContinuousLineSizes
struct ContinuousLineSizes
{
    std::any lineRange;
    double top;
    std::vector<std::any> sizes;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistnaceWidgetPlacement.ts :42 class WidgetPlacementContext
class WidgetPlacementContext
{
public:
    std::vector<std::any> availableSpaceSizes;
    std::vector<double> availableSpaceHeightPrefixSums;
    std::vector<std::any> availableSpaceSizesTransposed;
    std::any lineRangeInfo;
    std::any editorTrueContentWidth;
    std::function<void()> endOfLinePadding;
    std::any lineNumber;
    std::any previewEditorHeight;
    std::any layoutConstants;
    std::any targetLineNumber;
    std::any editorTrueContentRight;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistnaceWidgetPlacement.ts :112 function splitIntoContinuousLineRanges
inline std::any splitIntoContinuousLineRanges() { return {}; }

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViews_longDistanceHint_longDistnaceWidgetPlacement
