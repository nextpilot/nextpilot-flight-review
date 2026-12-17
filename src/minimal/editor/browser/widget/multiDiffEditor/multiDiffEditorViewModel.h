// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/multiDiffEditor/multiDiffEditorViewModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_multiDiffEditor_multiDiffEditorViewModel {

class MultiDiffEditorViewModel;
class DocumentDiffItemViewModel;

// 对位 widget/multiDiffEditor/multiDiffEditorViewModel.ts :23 class MultiDiffEditorViewModel
class MultiDiffEditorViewModel
{
public:
    std::any documents;
    std::any waitForNewDiffs;
    std::any items;
    std::any model;
};

// 对位 widget/multiDiffEditor/multiDiffEditorViewModel.ts :145 class DocumentDiffItemViewModel
class DocumentDiffItemViewModel
{
public:
    std::any diffEditorViewModelRef;
    std::any waitForInitialDiffOr1s;
    std::any isActive;
    std::any isFirst;
    std::any documentDiffItemRef;
    std::any editorViewModel;
    std::any originalTextModel;
    std::any modifiedTextModel;
    std::any diffEditorViewModelStore;
    std::any hideUnchangedRegions;
    std::any enabled;
    std::any original;
    std::any modified;
};

} // namespace nextpilot::plotscope::editor::widget_multiDiffEditor_multiDiffEditorViewModel
