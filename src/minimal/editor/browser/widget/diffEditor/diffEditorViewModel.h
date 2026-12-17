// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/diffEditorViewModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_diffEditorViewModel {

// 对位 widget/diffEditor/diffEditorViewModel.ts :645 const enum RevealPreference
enum class RevealPreference
{
    FromCloserSide = 0,
    FromTop = 1,
    FromBottom = 2,
};

class DiffEditorViewModel;
struct SerializedState;
class DiffState;
class DiffMapping;
class UnchangedRegion;

// 对位 widget/diffEditor/diffEditorViewModel.ts :28 class DiffEditorViewModel
class DiffEditorViewModel
{
public:
    std::any isDiffUpToDate;
    std::any lastDiff;
    std::any diff;
    std::any unchangedRegions;
    std::any diffAlgorithm;
    std::any model;
    std::any options;
    std::any regions;
    std::any ignoreTrimWhitespace;
    std::any maxComputationTimeMs;
    std::any computeMoves;
    std::any collapsedRegions;
    std::any changes;
    std::any moves;
    std::any identical;
    std::any quitEarly;
    std::any mappings;
    std::any movedTexts;
    std::any lineRangeMapping;
    std::any originalLineCount;
    std::any modifiedLineCount;
    std::any minHiddenLineCount;
    std::any minContext;
    std::any visibleLineCountTop;
    std::any visibleLineCountBottom;
    std::any originalLineNumber;
    std::any modifiedLineNumber;
    std::any lineCount;
};

// 对位 widget/diffEditor/diffEditorViewModel.ts :411 interface SerializedState
struct SerializedState
{
    std::any collapsedRegions;
};

// 对位 widget/diffEditor/diffEditorViewModel.ts :415 class DiffState
class DiffState
{
public:
    std::any mappings;
    std::any movedTexts;
    std::any identical;
    std::any quitEarly;
};

// 对位 widget/diffEditor/diffEditorViewModel.ts :433 class DiffMapping
class DiffMapping
{
public:
    std::any lineRangeMapping;
};

// 对位 widget/diffEditor/diffEditorViewModel.ts :458 class UnchangedRegion
class UnchangedRegion
{
public:
    std::any changes;
    std::any originalLineCount;
    std::any modifiedLineCount;
    std::any minHiddenLineCount;
    std::any minContext;
    std::any visibleLineCountTop;
    std::any visibleLineCountBottom;
    std::any originalLineNumber;
    std::any modifiedLineNumber;
    std::any lineCount;
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_diffEditorViewModel
