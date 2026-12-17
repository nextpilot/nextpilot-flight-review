// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/viewCursors/viewCursors.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_viewCursors_viewCursors {

class ViewCursors;

// 对位 viewParts/viewCursors/viewCursors.ts :30 class ViewCursors
class ViewCursors
{
public:
    bool readOnly;
    std::any cursorBlinking;
    std::any cursorStyle;
    QString cursorSmoothCaretAnimation;
    bool editContextEnabled;
    bool selectionIsEmpty;
    bool isComposingInput;
    bool isVisible;
    std::any domNode;
    std::any startCursorBlinkAnimation;
    std::any cursorFlatBlinkInterval;
    bool blinkingEnabled;
    bool editorHasFocus;
    std::any primaryCursor;
    std::vector<std::any> secondaryCursors;
    std::vector<std::any> renderData;
    QString foreground;
    QString background;
    QString class_;
};

} // namespace nextpilot::plotscope::editor::viewParts_viewCursors_viewCursors
