// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/inlineEditsLongDistanceHint.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::
    inlineCompletions_browser_view_inlineEdits_inlineEditsViews_longDistanceHint_inlineEditsLongDistanceHint {

class InlineEditsLongDistanceHint;
struct ILongDistanceHint;
struct ILongDistanceViewState;

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/inlineEditsLongDistanceHint.ts :58 class InlineEditsLongDistanceHint
class InlineEditsLongDistanceHint
{
public:
    std::any viewWithElement;
    std::any editor;
    std::any viewState;
    std::any previewTextModel;
    std::any tabAction;
    std::any border;
    std::any background;
    std::any diff;
    std::any model;
    std::any inlineSuggestInfo;
    std::any showInlineEditMenu;
    std::any nextCursorPosition;
    std::any target;
    std::any domNode;
    std::any position;
    std::any allowEditorOverflow;
    std::any minContentWidthInPx;
    std::any horizontalWidgetRange;
    std::any verticalWidgetRange;
    std::any spaceBefore;
    std::any content;
    std::any spaceAfter;
    std::any codeEditorSize;
    std::any codeScrollLeft;
    std::any contentLeft;
    std::any desiredPreviewEditorScrollLeft;
    std::any class_;
    std::any style;
    std::any overflow;
    std::any top;
    std::any left;
    std::any display;
    std::any cursor;
    std::any padding;
    std::any boxSizing;
    std::any borderRadius;
    std::any flexDirection;
    std::any opacity;
    std::any transition;
    std::any onmousedown;
    std::function<void()> onclick;
    std::any pointerEvents;
    double lineNumber;
    bool isVisible;
    std::any hint;
    double newTextLineCount;
    std::any edit;
    std::any editorType;
    std::any trueContent;
    std::any minimap;
    std::any verticalScrollbar;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/inlineEditsLongDistanceHint.ts :507 interface ILongDistanceHint
struct ILongDistanceHint
{
    double lineNumber;
    bool isVisible;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/inlineEditsLongDistanceHint.ts :512 interface ILongDistanceViewState
struct ILongDistanceViewState
{
    std::any hint;
    double newTextLineCount;
    std::any edit;
    std::vector<std::any> diff;
    std::any nextCursorPosition;
    std::any editorType;
    std::any target;
    std::any model;
    std::any inlineSuggestInfo;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/inlineEditsLongDistanceHint.ts :554 function drawEditorWidths
inline std::any drawEditorWidths() { return {}; }

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/inlineEditsLongDistanceHint.ts :574 function scrollToReveal
inline std::any scrollToReveal() { return {}; }

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViews_longDistanceHint_inlineEditsLongDistanceHint
