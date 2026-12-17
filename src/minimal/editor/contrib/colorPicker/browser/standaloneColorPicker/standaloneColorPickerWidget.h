// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/colorPicker/browser/standaloneColorPicker/standaloneColorPickerWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::colorPicker_browser_standaloneColorPicker_standaloneColorPickerWidget {

class StandaloneColorPickerResult;
class StandaloneColorPickerWidget;

// 对位 colorPicker/browser/standaloneColorPicker/standaloneColorPickerWidget.ts :28 class StandaloneColorPickerResult
class StandaloneColorPickerResult
{
public:
    std::any value;
    bool foundInEditor;
    std::any position;
    std::any standaloneColorPickerParticipant;
    std::any body;
    std::any colorHover;
    std::any selectionSetInEditor;
    std::vector<std::any> selections;
    std::any renderedHoverParts;
    std::any renderedStatusBar;
    std::any editor;
    std::any standaloneColorPickerVisible;
    std::any standaloneColorPickerFocused;
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
    std::any secondaryPosition;
    std::any preference;
    std::any positionAffinity;
    std::any range;
    std::any color;
    std::any statusBar;
    std::function<void()> onContentsChanged;
    std::function<void()> setMinimumDimensions;
    std::function<void()> hide;
    std::function<void()> focus;
};

// 对位 colorPicker/browser/standaloneColorPicker/standaloneColorPickerWidget.ts :39 class StandaloneColorPickerWidget
class StandaloneColorPickerWidget
{
public:
    std::any position;
    std::any standaloneColorPickerParticipant;
    std::any body;
    std::any colorHover;
    std::any selectionSetInEditor;
    std::vector<std::any> selections;
    std::any renderedHoverParts;
    std::any renderedStatusBar;
    std::any editor;
    std::any standaloneColorPickerVisible;
    std::any standaloneColorPickerFocused;
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
    std::any secondaryPosition;
    std::any preference;
    std::any positionAffinity;
    std::any range;
    std::any color;
    std::any statusBar;
    std::function<void()> onContentsChanged;
    std::function<void()> setMinimumDimensions;
    std::function<void()> hide;
    std::function<void()> focus;
};

} // namespace nextpilot::plotscope::editor::colorPicker_browser_standaloneColorPicker_standaloneColorPickerWidget
