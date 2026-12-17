// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/observableCodeEditor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::observableCodeEditor {

class ObservableCodeEditor;
struct IObservableOverlayWidget;
struct IObservableContentWidget;

// 对位 observableCodeEditor.ts :23 function observableCodeEditor
inline std::any observableCodeEditor() { return {}; }

// 对位 observableCodeEditor.ts :27 class ObservableCodeEditor
class ObservableCodeEditor
{
public:
    std::any currentTransaction;
    std::any model;
    std::any versionId;
    std::any selections;
    std::function<void()> dispose;
    std::function<void()> getDomNode;
    std::function<void()> getPosition;
    std::function<void()> getId;
    std::any allowEditorOverflow;
    std::function<void()> getMinContentWidthInPx;
    std::any useDisplayNone;
    std::function<void()> afterRender;
    std::any position;
    std::any minContentWidthInPx;
};

// 对位 observableCodeEditor.ts :576 interface IObservableOverlayWidget
struct IObservableOverlayWidget
{
    std::any position;
    std::any minContentWidthInPx;
};

// 对位 observableCodeEditor.ts :583 interface IObservableContentWidget
struct IObservableContentWidget
{
    std::any position;
};

} // namespace nextpilot::plotscope::editor::observableCodeEditor
