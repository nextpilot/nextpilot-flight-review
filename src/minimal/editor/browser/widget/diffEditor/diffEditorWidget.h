// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/diffEditorWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_diffEditorWidget {

struct IDiffCodeEditorWidgetOptions;
class DiffEditorWidget;

// 对位 widget/diffEditor/diffEditorWidget.ts :53 interface IDiffCodeEditorWidgetOptions
struct IDiffCodeEditorWidgetOptions
{
    std::optional<std::any> variant;
    std::optional<std::any> originalEditor;
    std::optional<std::any> modifiedEditor;
    std::optional<std::function<void()>> runWithOriginalEditorScrollAnchor;
    std::optional<std::function<void()>> runWithModifiedEditorScrollAnchor;
};

// 对位 widget/diffEditor/diffEditorWidget.ts :62 class DiffEditorWidget
class DiffEditorWidget
{
public:
    std::any rootSizeObserver;
    std::any sashLayout;
    std::any sash;
    std::any accessibleDiffViewer;
    std::any options;
    std::any editors;
    std::any overviewRulerPart;
    std::any gutter;
    std::any allUnchangedRegionsShown;
    std::any domElement;
    std::any codeEditorWidgetOptions;
    std::any modifiedEditor;
    std::any originalEditor;
    std::any height;
    std::any width;
    std::any original;
    std::any modified;
    std::any modelState;
    std::any onDidUpdateDiff;
    std::any changes;
    std::any changes2;
    std::any identical;
    std::any quitEarly;
    std::any range;
    std::any text;
    std::any charChanges;
    std::any originalStartLineNumber;
    std::any originalStartColumn;
    std::any originalEndLineNumber;
    std::any originalEndColumn;
    std::any modifiedStartLineNumber;
    std::any modifiedStartColumn;
    std::any modifiedEndLineNumber;
    std::any modifiedEndColumn;
};

// 对位 widget/diffEditor/diffEditorWidget.ts :850 function toLineChanges
inline std::any toLineChanges() { return {}; }

} // namespace nextpilot::plotscope::editor::widget_diffEditor_diffEditorWidget
