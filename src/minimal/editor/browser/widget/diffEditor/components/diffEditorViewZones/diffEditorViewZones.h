// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/components/diffEditorViewZones/diffEditorViewZones.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_components_diffEditorViewZones_diffEditorViewZones {

class DiffEditorViewZones;
struct ILineRangeAlignment;
struct AdditionalLineHeightInfo;

// 对位 widget/diffEditor/components/diffEditorViewZones/diffEditorViewZones.ts :43 class DiffEditorViewZones
class DiffEditorViewZones
{
public:
    std::any originalScrollTop;
    std::any modifiedScrollTop;
    std::any viewZones;
    std::any targetWindow;
    std::any editors;
    std::any diffModel;
    std::any options;
    std::any diffEditorWidget;
    std::function<void()> canIgnoreViewZoneUpdateEvent;
    std::any origViewZonesToIgnore;
    std::any modViewZonesToIgnore;
    std::any afterLineNumber;
    std::any domNode;
    std::any heightInPx;
    std::any showInHiddenAreas;
    std::any suppressMouseDown;
    std::function<void()> getLineContent;
    std::function<void()> getLineInjectedText;
    std::any minWidthInPx;
    std::any originalRange;
    std::any modifiedRange;
    double originalHeightInPx;
    double modifiedHeightInPx;
    std::optional<std::any> diff;
    std::any originalEditor;
    std::any modifiedEditor;
    std::any diffs;
    std::any originalEditorAlignmentViewZones;
    std::any modifiedEditorAlignmentViewZones;
    std::any innerHunkAlignment;
    std::any lineNumber;
};

// 对位 widget/diffEditor/components/diffEditorViewZones/diffEditorViewZones.ts :458 interface ILineRangeAlignment
struct ILineRangeAlignment
{
    std::any originalRange;
    std::any modifiedRange;
    double originalHeightInPx;
    double modifiedHeightInPx;
    std::optional<std::any> diff;
    std::any originalEditor;
    std::any modifiedEditor;
    std::any diffs;
    std::any originalEditorAlignmentViewZones;
    std::any modifiedEditorAlignmentViewZones;
    std::any innerHunkAlignment;
    std::any lineNumber;
    std::any heightInPx;
};

// 对位 widget/diffEditor/components/diffEditorViewZones/diffEditorViewZones.ts :606 interface AdditionalLineHeightInfo
struct AdditionalLineHeightInfo
{
    double lineNumber;
    double heightInPx;
};

// 对位 widget/diffEditor/components/diffEditorViewZones/diffEditorViewZones.ts :647 function allowsTrueInlineDiffRendering
inline std::any allowsTrueInlineDiffRendering() { return {}; }

// 对位 widget/diffEditor/components/diffEditorViewZones/diffEditorViewZones.ts :657 function rangeIsSingleLine
inline std::any rangeIsSingleLine() { return {}; }

} // namespace nextpilot::plotscope::editor::widget_diffEditor_components_diffEditorViewZones_diffEditorViewZones
