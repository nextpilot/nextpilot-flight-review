// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineSuggestionsView.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineSuggestionsView {

class InlineSuggestionsView;

// 对位 inlineCompletions/browser/view/inlineSuggestionsView.ts :27 class InlineSuggestionsView
class InlineSuggestionsView
{
public:
    std::any editor;
    std::any model;
    std::any focusIsInMenu;
    std::any ghostText;
    std::function<void()> handleInlineCompletionShown;
    std::any warning;
    std::any useSyntaxHighlighting;
    std::any highlightShortSuggestions;
    std::any displayRange;
    std::any tabAction;
    std::any gutterIndicatorOffset;
    std::any inlineSuggestion;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineSuggestionsView
