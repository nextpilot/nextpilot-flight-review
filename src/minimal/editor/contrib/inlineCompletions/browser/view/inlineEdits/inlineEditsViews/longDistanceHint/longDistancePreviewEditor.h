// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistancePreviewEditor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::
    inlineCompletions_browser_view_inlineEdits_inlineEditsViews_longDistanceHint_longDistancePreviewEditor {

struct ILongDistancePreviewProps;
class LongDistancePreviewEditor;

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistancePreviewEditor.ts :30 interface ILongDistancePreviewProps
struct ILongDistancePreviewProps
{
    std::any nextCursorPosition;
    std::vector<std::any> diff;
    std::any model;
    std::any inlineSuggestInfo;
    std::optional<bool> showInlineEditMenu;
    std::any target;
    std::any parentEditorObs;
    std::any previewTextModel;
    std::any properties;
    std::any parentEditor;
    std::any tabAction;
    std::any jumpToPosition;
    QString mode;
    double targetLineNumber;
    std::any visibleLineRange;
    std::any textModel;
    std::any glyphMargin;
    std::any lineNumbers;
    std::any minimap;
    std::any guides;
    std::any indentation;
    std::any bracketPairs;
    std::any bracketPairsHorizontal;
    std::any highlightActiveIndentation;
    std::any editContext;
    std::any rulers;
    std::any padding;
    std::any selectOnLineNumbers;
    std::any selectionHighlight;
    std::any columnSelection;
    std::any overviewRulerBorder;
    std::any overviewRulerLanes;
    std::any revealHorizontalRightPadding;
    std::any bracketPairColorization;
    std::any scrollBeyondLastLine;
    std::any scrollbar;
    std::any vertical;
    std::any horizontal;
    std::any handleMouseWheel;
    std::any readOnly;
    std::any wordWrap;
    std::any wordWrapOverride1;
    std::any wordWrapOverride2;
    std::any contextKeyValues;
    std::any contributions;
    std::any maxEditorWidth;
    std::any contentWidth;
    std::any nonContentWidth;
    std::any className;
    std::any description;
    std::any isWholeLine;
    std::any zIndex;
    std::any shouldFillLineOnLineBreak;
    std::any range;
    std::any options;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/longDistanceHint/longDistancePreviewEditor.ts :54 class LongDistancePreviewEditor
class LongDistancePreviewEditor
{
public:
    std::any parentEditorObs;
    std::any previewTextModel;
    std::any properties;
    std::any parentEditor;
    std::any tabAction;
    std::any jumpToPosition;
    QString mode;
    double targetLineNumber;
    std::any visibleLineRange;
    std::any textModel;
    std::vector<std::any> diff;
    std::any glyphMargin;
    std::any lineNumbers;
    std::any minimap;
    std::any guides;
    std::any indentation;
    std::any bracketPairs;
    std::any bracketPairsHorizontal;
    std::any highlightActiveIndentation;
    std::any editContext;
    std::any rulers;
    std::any padding;
    std::any selectOnLineNumbers;
    std::any selectionHighlight;
    std::any columnSelection;
    std::any overviewRulerBorder;
    std::any overviewRulerLanes;
    std::any revealHorizontalRightPadding;
    std::any bracketPairColorization;
    std::any scrollBeyondLastLine;
    std::any scrollbar;
    std::any vertical;
    std::any horizontal;
    std::any handleMouseWheel;
    std::any readOnly;
    std::any wordWrap;
    std::any wordWrapOverride1;
    std::any wordWrapOverride2;
    std::any contextKeyValues;
    std::any contributions;
    std::any maxEditorWidth;
    std::any contentWidth;
    std::any nonContentWidth;
    std::any className;
    std::any description;
    std::any isWholeLine;
    std::any zIndex;
    std::any shouldFillLineOnLineBreak;
    std::any range;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViews_longDistanceHint_longDistancePreviewEditor
