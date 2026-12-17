// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/features/movedBlocksLinesFeature.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_features_movedBlocksLinesFeature {

class MovedBlocksLinesFeature;
class LinesLayout;
class MovedBlockOverlayWidget;

// 对位 widget/diffEditor/features/movedBlocksLinesFeature.ts :25 class MovedBlocksLinesFeature
class MovedBlocksLinesFeature
{
public:
    std::any element;
    std::any rootElement;
    std::any diffModel;
    std::any originalEditorLayoutInfo;
    std::any modifiedEditorLayoutInfo;
    std::any editors;
    std::any original;
    std::any modified;
    std::any changeTracker;
    std::function<void()> createChangeSummary;
    std::function<void()> handleChange;
};

// 对位 widget/diffEditor/features/movedBlocksLinesFeature.ts :260 class LinesLayout
class LinesLayout
{
public:
    std::any trackCount;
    std::vector<double> trackPerLineIdx;
};

// 对位 widget/diffEditor/features/movedBlocksLinesFeature.ts :297 class MovedBlockOverlayWidget
class MovedBlockOverlayWidget
{
public:
    std::any editor;
    std::any viewZone;
    std::any move;
    std::any kind;
    std::any diffModel;
    std::any paddingRight;
    std::any highlightToggledItems;
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_features_movedBlocksLinesFeature
