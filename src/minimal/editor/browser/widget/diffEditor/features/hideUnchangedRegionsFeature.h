// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/features/hideUnchangedRegionsFeature.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_features_hideUnchangedRegionsFeature {

class HideUnchangedRegionsFeature;
class CompactCollapsedCodeOverlayWidget;
class CollapsedCodeOverlayWidget;
struct IDiffEditorBreadcrumbsSource;

// 对位 widget/diffEditor/features/hideUnchangedRegionsFeature.ts :34 class HideUnchangedRegionsFeature
class HideUnchangedRegionsFeature
{
public:
    std::function<void()> getAt;
    std::any viewZones;
    std::vector<std::any> origViewZones;
    std::vector<std::any> modViewZones;
    std::any editors;
    std::any diffModel;
    std::any options;
    std::function<void()> runWithOriginalEditorScrollAnchor;
    std::function<void()> runWithModifiedEditorScrollAnchor;
    std::any variant;
    std::any description;
    std::any className;
    std::any isWholeLine;
    std::any glyphMarginHoverMessage;
    std::any glyphMarginClassName;
    std::any zIndex;
    std::any range;
};

// 对位 widget/diffEditor/features/hideUnchangedRegionsFeature.ts :279 class CompactCollapsedCodeOverlayWidget
class CompactCollapsedCodeOverlayWidget
{
public:
    std::any editor;
    std::any viewZone;
    std::any unchangedRegion;
    std::any hide;
};

// 对位 widget/diffEditor/features/hideUnchangedRegionsFeature.ts :312 class CollapsedCodeOverlayWidget
class CollapsedCodeOverlayWidget
{
public:
    std::any editor;
    std::any viewZone;
    std::any unchangedRegion;
    std::any unchangedRegionRange;
    std::any hide;
    std::any modifiedOutlineSource;
    std::function<void()> revealModifiedHiddenLine;
    std::any options;
    std::function<void()> runWithScrollAnchor;
    std::any compactControl;
    std::any content;
    std::any style;
};

// 对位 widget/diffEditor/features/hideUnchangedRegionsFeature.ts :601 interface IDiffEditorBreadcrumbsSource
struct IDiffEditorBreadcrumbsSource
{
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_features_hideUnchangedRegionsFeature
