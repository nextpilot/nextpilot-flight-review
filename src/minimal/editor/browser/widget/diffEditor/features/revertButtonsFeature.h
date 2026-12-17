// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/features/revertButtonsFeature.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_features_revertButtonsFeature {

class RevertButtonsFeature;
class RevertButton;

// 对位 widget/diffEditor/features/revertButtonsFeature.ts :24 class RevertButtonsFeature
class RevertButtonsFeature
{
public:
    std::any editors;
    std::any diffModel;
    std::any options;
    std::any widget;
    std::any rangeMappings;
    QString id;
    std::any lineNumber;
    std::any diffs;
    std::any revertSelection;
    std::any title;
    std::any lane;
    std::any range;
    std::any startColumn;
    std::any startLineNumber;
    std::any endColumn;
    std::any endLineNumber;
    std::any zIndex;
};

// 对位 widget/diffEditor/features/revertButtonsFeature.ts :107 class RevertButton
class RevertButton
{
public:
    QString id;
    std::any lineNumber;
    std::any widget;
    std::any diffs;
    std::any revertSelection;
    std::any title;
    std::any lane;
    std::any range;
    std::any startColumn;
    std::any startLineNumber;
    std::any endColumn;
    std::any endLineNumber;
    std::any zIndex;
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_features_revertButtonsFeature
