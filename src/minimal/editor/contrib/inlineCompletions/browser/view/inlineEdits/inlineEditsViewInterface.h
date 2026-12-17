// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/inlineEditsViewInterface.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViewInterface {

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViewInterface.ts :11 enum InlineEditTabAction
enum class InlineEditTabAction
{
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViewInterface.ts :34 enum InlineCompletionViewKind
enum class InlineCompletionViewKind
{
};

class InlineEditClickEvent;
struct IInlineEditsView;
class InlineCompletionViewData;

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViewInterface.ts :17 class InlineEditClickEvent
class InlineEditClickEvent
{
public:
    std::any event;
    std::any alternativeAction;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViewInterface.ts :27 interface IInlineEditsView
struct IInlineEditsView
{
    std::any isHovered;
    std::optional<std::any> minEditorScrollHeight;
    std::any onDidClick;
};

// 对位 inlineCompletions/browser/view/inlineEdits/inlineEditsViewInterface.ts :47 class InlineCompletionViewData
class InlineCompletionViewData
{
public:
    std::any longDistanceHintVisible;
    std::any longDistanceHintDistance;
    std::any isForAnotherDocument;
    std::any cursorColumnDistance;
    std::any cursorLineDistance;
    std::any lineCountOriginal;
    std::any lineCountModified;
    std::any characterCountOriginal;
    std::any characterCountModified;
    std::any disjointReplacements;
    std::optional<bool> sameShapeReplacements;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_inlineEditsViewInterface
