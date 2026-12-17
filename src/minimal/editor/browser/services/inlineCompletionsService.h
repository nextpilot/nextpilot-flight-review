// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/services/inlineCompletionsService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::services_inlineCompletionsService {

struct IInlineCompletionsService;
class InlineCompletionsService;
class SnoozeInlineCompletion;
class CancelSnoozeInlineCompletion;

// 对位 services/inlineCompletionsService.ts :19 const IInlineCompletionsService
inline const std::any IInlineCompletionsService{};

// 对位 services/inlineCompletionsService.ts :60 class InlineCompletionsService
class InlineCompletionsService
{
public:
    std::any onDidChangeIsSnoozing;
    std::any snoozeTimeEnd;
    std::any timer;
    std::any lastCompletionId;
    std::vector<std::any> recentCompletionIds;
    std::any owner;
    std::any comment;
    std::any deltaSeconds;
    std::any totalSeconds;
    std::any id;
    std::any title;
    std::any precondition;
    std::any f1;
    std::any label;
    std::any value;
    std::any description;
    std::any placeHolder;
    std::any activeItem;
    std::any prompt;
    std::any validateInput;
};

// 对位 services/inlineCompletionsService.ts :182 class SnoozeInlineCompletion
class SnoozeInlineCompletion
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any f1;
    std::any label;
    std::any value;
    std::any description;
    std::any placeHolder;
    std::any activeItem;
    std::any prompt;
    std::any validateInput;
};

// 对位 services/inlineCompletionsService.ts :282 class CancelSnoozeInlineCompletion
class CancelSnoozeInlineCompletion
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any f1;
};

} // namespace nextpilot::plotscope::editor::services_inlineCompletionsService
