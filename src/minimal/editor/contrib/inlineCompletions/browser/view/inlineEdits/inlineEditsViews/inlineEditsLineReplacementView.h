// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/inlineEditsViews/inlineEditsLineReplacementView.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::
    inlineCompletions_browser_view_inlineEdits_inlineEditsViews_inlineEditsLineReplacementView {

class InlineEditsLineReplacementView;
struct Replacement;

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/inlineEditsLineReplacementView.ts :31 class InlineEditsLineReplacementView
class InlineEditsLineReplacementView
{
public:
    std::any editor;
    std::any edit;
    std::any originalRange;
    std::any modifiedRange;
    std::vector<QString> modifiedLines;
    std::vector<std::any> replacements;
    std::any editorType;
    std::any tabAction;
    std::any minContentWidthRequired;
    std::any class_;
    std::any style;
    std::any position;
    std::any overflow;
    std::any pointerEvents;
    std::any borderRadius;
    std::any border;
    std::any boxSizing;
    std::any background;
    std::any boxShadow;
    std::any cursor;
    std::any onmousedown;
    std::function<void()> onclick;
    std::any fontFamily;
    std::any fontSize;
    std::any fontWeight;
    std::any whiteSpace;
    std::any domNode;
    std::any minContentWidthInPx;
    std::any allowEditorOverflow;
    std::any previousViewZoneInfo;
    std::any afterLineNumber;
    std::any heightInPx;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViews/inlineEditsLineReplacementView.ts :386 interface Replacement
struct Replacement
{
    std::any originalRange;
    std::any modifiedRange;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViews_inlineEditsLineReplacementView
