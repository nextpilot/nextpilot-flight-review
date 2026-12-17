// 本文件对位 VSCode 1.148.0 src/vs/editor/common/codeAction/common/types.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::codeAction_common_types {

// 对位 codeAction/common/types.ts :30 const enum CodeActionAutoApply
enum class CodeActionAutoApply
{
};

// 对位 codeAction/common/types.ts :36 enum CodeActionTriggerSource
enum class CodeActionTriggerSource
{
};

struct CodeActionFilter;
struct CodeActionTrigger;
class CodeActionCommandArgs;
class CodeActionItem;
struct CodeActionSet;

// 对位 codeAction/common/types.ts :13 const CodeActionKind
inline const std::any CodeActionKind{};

// 对位 codeAction/common/types.ts :51 interface CodeActionFilter
struct CodeActionFilter
{
    std::optional<std::any> include;
    std::optional<std::vector<std::any>> excludes;
    std::optional<bool> includeSourceActions;
    std::optional<bool> onlyIncludePreferredActions;
};

// 对位 codeAction/common/types.ts :58 function mayIncludeActionsOfKind
inline std::any mayIncludeActionsOfKind() { return {}; }

// 对位 codeAction/common/types.ts :78 function filtersAction
inline std::any filtersAction() { return {}; }

// 对位 codeAction/common/types.ts :121 interface CodeActionTrigger
struct CodeActionTrigger
{
    std::any type;
    std::any triggerAction;
    std::optional<std::any> filter;
    std::optional<std::any> autoApply;
    std::optional<std::any> context;
    QString notAvailableMessage;
    std::any position;
};

// 对位 codeAction/common/types.ts :132 class CodeActionCommandArgs
class CodeActionCommandArgs
{
public:
    std::any default_;
    std::any kind;
    std::any apply;
    std::any preferred;
};

// 对位 codeAction/common/types.ts :171 class CodeActionItem
class CodeActionItem
{
public:
    std::any action;
    std::any provider;
    std::optional<std::any> highlightRange;
};

// 对位 codeAction/common/types.ts :195 interface CodeActionSet
struct CodeActionSet
{
    std::vector<std::any> validActions;
    std::vector<std::any> allActions;
    std::vector<std::any> documentation;
};

} // namespace nextpilot::plotscope::editor::codeAction_common_types
