// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/controller/commands.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_controller_commands {

class ShowNextInlineSuggestionAction;
class ShowPreviousInlineSuggestionAction;
class TriggerInlineSuggestionAction;
class AcceptNextWordOfInlineCompletion;
class AcceptNextLineOfInlineCompletion;
class AcceptInlineCompletion;
class AcceptInlineCompletionAlternativeAction;
class JumpToNextInlineEdit;
class HideInlineCompletion;
class ToggleInlineCompletionShowCollapsed;
class ToggleAlwaysShowInlineSuggestionToolbar;
class DevExtractReproSample;

// 对位 inlineCompletions/browser/controller/commands.ts :28 class ShowNextInlineSuggestionAction
class ShowNextInlineSuggestionAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any weight;
    std::any primary;
};

// 对位 inlineCompletions/browser/controller/commands.ts :48 class ShowPreviousInlineSuggestionAction
class ShowPreviousInlineSuggestionAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any weight;
    std::any primary;
};

// 对位 inlineCompletions/browser/controller/commands.ts :68 const providerIdSchemaUri
inline const std::any providerIdSchemaUri{};

// 对位 inlineCompletions/browser/controller/commands.ts :70 function inlineCompletionProviderGetMatcher
inline std::any inlineCompletionProviderGetMatcher() { return {}; }

// 对位 inlineCompletions/browser/controller/commands.ts :86 class TriggerInlineSuggestionAction
class TriggerInlineSuggestionAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any metadata;
    std::any description;
    std::any args;
    std::any name;
    std::any isOptional;
    std::any schema;
    std::any provider;
    std::any explicit_;
    std::any changeHint;
    std::any severity;
    std::any message;
};

// 对位 inlineCompletions/browser/controller/commands.ts :138 class AcceptNextWordOfInlineCompletion
class AcceptNextWordOfInlineCompletion
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any weight;
    std::any primary;
    std::any kbExpr;
    std::any menuOpts;
    std::any menuId;
    std::any title;
    std::any group;
    std::any order;
};

// 对位 inlineCompletions/browser/controller/commands.ts :164 class AcceptNextLineOfInlineCompletion
class AcceptNextLineOfInlineCompletion
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any weight;
    std::any menuOpts;
    std::any menuId;
    std::any title;
    std::any group;
    std::any order;
};

// 对位 inlineCompletions/browser/controller/commands.ts :188 class AcceptInlineCompletion
class AcceptInlineCompletion
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any menuOpts;
    std::any menuId;
    std::any title;
    std::any group;
    std::any order;
    std::any kbOpts;
    std::any primary;
    std::any weight;
    std::any kbExpr;
};

// 对位 inlineCompletions/browser/controller/commands.ts :248 class AcceptInlineCompletionAlternativeAction
class AcceptInlineCompletionAlternativeAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any menuOpts;
    std::any kbOpts;
    std::any primary;
    std::any weight;
};

// 对位 inlineCompletions/browser/controller/commands.ts :279 class JumpToNextInlineEdit
class JumpToNextInlineEdit
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any menuOpts;
    std::any menuId;
    std::any title;
    std::any group;
    std::any order;
    std::any when;
    std::any kbOpts;
    std::any primary;
    std::any weight;
    std::any kbExpr;
};

// 对位 inlineCompletions/browser/controller/commands.ts :314 class HideInlineCompletion
class HideInlineCompletion
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any weight;
    std::any primary;
    std::any menuOpts;
    std::any menuId;
    std::any title;
    std::any group;
    std::any order;
    std::any secondary;
    std::any when;
    std::any f1;
    std::any menu;
    std::any toggled;
    std::any alias;
};

// 对位 inlineCompletions/browser/controller/commands.ts :345 class ToggleInlineCompletionShowCollapsed
class ToggleInlineCompletionShowCollapsed
{
public:
    std::any id;
    std::any label;
    std::any precondition;
};

// 对位 inlineCompletions/browser/controller/commands.ts :371 class ToggleAlwaysShowInlineSuggestionToolbar
class ToggleAlwaysShowInlineSuggestionToolbar
{
public:
    std::any id;
    std::any title;
    std::any f1;
    std::any precondition;
    std::any menu;
    std::any group;
    std::any order;
    std::any toggled;
};

// 对位 inlineCompletions/browser/controller/commands.ts :397 class DevExtractReproSample
class DevExtractReproSample
{
public:
    std::any id;
    std::any label;
    std::any alias;
    std::any precondition;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_controller_commands
