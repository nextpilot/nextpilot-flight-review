// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/snippet/browser/snippetVariables.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::snippet_browser_snippetVariables {

class CompositeSnippetVariableResolver;
class SelectionBasedVariableResolver;
class ModelBasedVariableResolver;
struct IReadClipboardText;
class ClipboardBasedVariableResolver;
class CommentBasedVariableResolver;
class TimeBasedVariableResolver;
class WorkspaceBasedVariableResolver;
class RandomBasedVariableResolver;

// 对位 snippet/browser/snippetVariables.ts :20 const KnownSnippetVariableNames
inline const struct
{ // const 对象 KnownSnippetVariableNames
} KnownSnippetVariableNames{};

// 对位 snippet/browser/snippetVariables.ts :62 class CompositeSnippetVariableResolver
class CompositeSnippetVariableResolver
{
public:
    std::any model;
    std::any selection;
    std::any selectionIdx;
    std::any overtypingCapturer;
    std::any lineNumber;
    std::any column;
    std::any labelService;
    std::any readClipboardText;
    std::any selectionCount;
    bool spread;
    std::any timezoneName;
    std::any workspaceService;
};

// 对位 snippet/browser/snippetVariables.ts :79 class SelectionBasedVariableResolver
class SelectionBasedVariableResolver
{
public:
    std::any model;
    std::any selection;
    std::any selectionIdx;
    std::any overtypingCapturer;
    std::any lineNumber;
    std::any column;
    std::any labelService;
    std::any readClipboardText;
    std::any selectionCount;
    bool spread;
    std::any timezoneName;
    std::any workspaceService;
};

// 对位 snippet/browser/snippetVariables.ts :161 class ModelBasedVariableResolver
class ModelBasedVariableResolver
{
public:
    std::any labelService;
    std::any model;
    std::any readClipboardText;
    std::any selectionIdx;
    std::any selectionCount;
    bool spread;
    std::any selection;
    std::any timezoneName;
    std::any workspaceService;
};

// 对位 snippet/browser/snippetVariables.ts :208 interface IReadClipboardText
struct IReadClipboardText
{
    // 类型别名式/标记接口
};

// 对位 snippet/browser/snippetVariables.ts :212 class ClipboardBasedVariableResolver
class ClipboardBasedVariableResolver
{
public:
    std::any readClipboardText;
    std::any selectionIdx;
    std::any selectionCount;
    bool spread;
    std::any model;
    std::any selection;
    std::any timezoneName;
    std::any workspaceService;
};

// 对位 snippet/browser/snippetVariables.ts :245 class CommentBasedVariableResolver
class CommentBasedVariableResolver
{
public:
    std::any model;
    std::any selection;
    std::any timezoneName;
    std::any workspaceService;
};

// 对位 snippet/browser/snippetVariables.ts :270 class TimeBasedVariableResolver
class TimeBasedVariableResolver
{
public:
    std::any timezoneName;
};

// 对位 snippet/browser/snippetVariables.ts :329 class WorkspaceBasedVariableResolver
class WorkspaceBasedVariableResolver
{
public:
    std::any workspaceService;
};

// 对位 snippet/browser/snippetVariables.ts :379 class RandomBasedVariableResolver
class RandomBasedVariableResolver
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::snippet_browser_snippetVariables
