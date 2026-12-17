// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/inlineEditsViews/originalEditorInlineDiffView.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::
    inlineCompletions_browser_view_inlineEdits_inlineEditsViews_originalEditorInlineDiffView {

struct IOriginalEditorInlineDiffViewState;
class OriginalEditorInlineDiffView;
class InlineEditAttachedData;

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/originalEditorInlineDiffView.ts :22 interface IOriginalEditorInlineDiffViewState
struct IOriginalEditorInlineDiffViewState
{
    std::vector<std::any> diff;
    std::any modifiedText;
    QString mode;
    std::any editorType;
    std::any modifiedCodeEditor;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/originalEditorInlineDiffView.ts :31 class OriginalEditorInlineDiffView
class OriginalEditorInlineDiffView
{
public:
    std::any originalEditor;
    std::any state;
    std::any modifiedTextModel;
    std::any className;
    std::any description;
    std::any isWholeLine;
    std::any marginClassName;
    std::any zIndex;
    std::any shouldFillLineOnLineBreak;
    std::any range;
    std::any options;
    std::any inlineClassName;
    std::any before;
    std::any tokens;
    std::any content;
    std::any cursorStops;
    std::any attachedData;
    std::any showIfCollapsed;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/originalEditorInlineDiffView.ts :251 class InlineEditAttachedData
class InlineEditAttachedData
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViews_originalEditorInlineDiffView
