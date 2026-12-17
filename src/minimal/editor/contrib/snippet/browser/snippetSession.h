// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/snippet/browser/snippetSession.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::snippet_browser_snippetSession {

class OneSnippet;
struct ISnippetSessionInsertOptions;
struct ISnippetEdit;
class SnippetSession;

// 对位 snippet/browser/snippetSession.ts :28 class OneSnippet
class OneSnippet
{
public:
    std::optional<std::any> placeholderDecorations;
    std::vector<std::vector<std::any>> placeholderGroups;
    std::any offset;
    double placeholderGroupsIdx;
    std::any nestingLevel;
    std::any active;
    std::any inactive;
    std::any activeFinal;
    std::any inactiveFinal;
    std::any editor;
    std::any snippet;
    QString snippetLineLeadingWhitespace;
    double overwriteBefore;
    double overwriteAfter;
    bool adjustWhitespace;
    std::any clipboardText;
    std::any overtypingCapturer;
    std::any range;
    QString template_;
    std::optional<bool> keepWhitespace;
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
    std::any snippets;
    std::vector<std::any> templateMerges;
    std::any options;
};

// 对位 snippet/browser/snippetSession.ts :403 interface ISnippetSessionInsertOptions
struct ISnippetSessionInsertOptions
{
    double overwriteBefore;
    double overwriteAfter;
    bool adjustWhitespace;
    std::any clipboardText;
    std::any overtypingCapturer;
};

// 对位 snippet/browser/snippetSession.ts :419 interface ISnippetEdit
struct ISnippetEdit
{
    std::any range;
    QString template_;
    std::optional<bool> keepWhitespace;
};

// 对位 snippet/browser/snippetSession.ts :425 class SnippetSession
class SnippetSession
{
public:
    std::any startLineNumber;
    std::any startColumn;
    std::any endLineNumber;
    std::any endColumn;
    std::any snippets;
    std::vector<std::any> templateMerges;
    std::any editor;
    std::any template_;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::snippet_browser_snippetSession
