// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/suggestWidgetAdapter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_suggestWidgetAdapter {

class SuggestWidgetAdaptor;
class SuggestItemInfo;
class ObservableSuggestWidgetAdapter;

// 对位 inlineCompletions/browser/model/suggestWidgetAdapter.ts :24 class SuggestWidgetAdaptor
class SuggestWidgetAdaptor
{
public:
    std::any isSuggestWidgetVisible;
    std::any currentSuggestItemInfo;
    std::any onDidSelectedItemChange;
    std::any editor;
    std::function<void()> suggestControllerPreselector;
    std::function<void()> onWillAccept;
    std::any priority;
    std::function<void()> select;
    std::any range;
    std::any insertText;
    std::any completionItemKind;
    std::any isSnippetText;
    std::any listIncomplete;
    std::any editorObs;
    std::function<void()> handleSuggestAccepted;
};

// 对位 inlineCompletions/browser/model/suggestWidgetAdapter.ts :180 class SuggestItemInfo
class SuggestItemInfo
{
public:
    std::any range;
    std::any insertText;
    std::any completionItemKind;
    std::any isSnippetText;
    std::any listIncomplete;
    std::any editorObs;
    std::function<void()> handleSuggestAccepted;
    std::function<void()> suggestControllerPreselector;
};

// 对位 inlineCompletions/browser/model/suggestWidgetAdapter.ts :244 class ObservableSuggestWidgetAdapter
class ObservableSuggestWidgetAdapter
{
public:
    std::any editorObs;
    std::function<void()> handleSuggestAccepted;
    std::function<void()> suggestControllerPreselector;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_suggestWidgetAdapter
