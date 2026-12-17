// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/components/diffEditorEditors.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_components_diffEditorEditors {

class DiffEditorEditors;

// 对位 widget/diffEditor/components/diffEditorEditors.ts :24 class DiffEditorEditors
class DiffEditorEditors
{
public:
    std::any originalEditorElement;
    std::any modifiedEditorElement;
    std::any options;
    std::any argCodeEditorWidgetOptions;
    std::function<void()> createInnerEditor;
    std::any changeTracker;
    std::function<void()> createChangeSummary;
    std::function<void()> handleChange;
    std::any contentHeight;
    std::any contentWidth;
    std::any contentHeightChanged;
    std::any contentWidthChanged;
    std::any dimension;
    std::any height;
    std::any width;
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_components_diffEditorEditors
