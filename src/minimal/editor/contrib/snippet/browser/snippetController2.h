// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/snippet/browser/snippetController2.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::snippet_browser_snippetController2 {

struct ISnippetInsertOptions;
class SnippetController2;

// 对位 snippet/browser/snippetController2.ts :30 interface ISnippetInsertOptions
struct ISnippetInsertOptions
{
    double overwriteBefore;
    double overwriteAfter;
    bool adjustWhitespace;
    bool undoStopBefore;
    bool undoStopAfter;
    std::any clipboardText;
    std::any overtypingCapturer;
    std::optional<std::any> reason;
};

// 对位 snippet/browser/snippetController2.ts :51 class SnippetController2
class SnippetController2
{
public:
    std::any inSnippet;
    std::any hasNextTabstop;
    std::any hasPrevTabstop;
    std::any inSnippetChoice;
    std::optional<std::any> session;
    std::any modelVersionId;
    std::optional<std::any> currentChoice;
    std::optional<std::any> choiceCompletions;
    std::any editor;
    std::any template_;
    std::optional<std::any> opts;
    std::any debugDisplayName;
    std::function<void()> provideCompletionItems;
    std::any kind;
    std::any label;
    std::any insertText;
    std::any sortText;
    std::any range;
    std::any filterText;
    std::any command;
    std::any language;
    std::any pattern;
    std::any scheme;
    std::any exclusive;
    std::any id;
    std::any precondition;
    std::any handler;
    std::any kbOpts;
    std::any weight;
    std::any kbExpr;
    std::any primary;
    std::any when;
    std::any secondary;
};

} // namespace nextpilot::plotscope::editor::snippet_browser_snippetController2
