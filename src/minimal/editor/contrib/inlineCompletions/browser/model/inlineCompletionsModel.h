// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/inlineCompletionsModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_inlineCompletionsModel {

// 对位 inlineCompletions/browser/model/inlineCompletionsModel.ts :1225 enum VersionIdChangeReason
enum class VersionIdChangeReason
{
    Undo = 0,
    Redo = 1,
    AcceptWord = 2,
    Other = 3,
};

class InlineCompletionsModel;
struct Repro;
class FadeoutDecoration;
template <typename T> class DisposableCallback;

// 对位 inlineCompletions/browser/model/inlineCompletionsModel.ts :59 class InlineCompletionsModel
class InlineCompletionsModel
{
public:
    std::any typing;
    std::any textModel;
    std::any selectedSuggestItem;
    std::any textModelVersionId;
    std::any positions;
    std::any debounceValue;
    std::any enabled;
    std::function<void()> isSuppressed;
    std::any editor;
    std::any alternateTextModelVersionId;
    std::any inlineCompletion;
    std::any lastShownInlineCompletionInfo;
    std::any lastAcceptedInlineCompletionInfo;
    std::any owner;
    std::any changeTracker;
    std::function<void()> createChangeSummary;
    std::function<void()> handleChange;
    std::any dontRefetch;
    std::any preserveCurrentCompletion;
    std::any inlineCompletionTriggerKind;
    std::any onlyRequestInlineEdits;
    std::any shouldDebounce;
    std::any provider;
    std::any changeHint;
    std::any textChange;
    std::any changeReason;
    std::any editorType;
    std::any startTime;
    std::any languageId;
    std::any typingInterval;
    std::any typingIntervalCharacterCount;
    std::any availableProviders;
    std::any sku;
    std::any triggerKind;
    std::any selectedSuggestionInfo;
    std::any includeInlineCompletions;
    std::any includeInlineEdits;
    std::any requestIssuedDateTime;
    std::any earliestShownDateTime;
    std::any inlineCompletions;
    std::any lastTriggerKind;
    std::any kind;
    std::vector<std::any> edits;
    std::any primaryGhostText;
    std::vector<std::any> ghostTexts;
    std::any suggestItem;
    std::any inlineSuggestion;
    std::any cursorAtInlineEdit;
    std::any nextEditUri;
    std::function<void()> equalsFn;
    std::any nes;
    std::any requestUuid;
    std::any providerId;
    std::any correlationId;
    std::any characters;
    std::any count;
    std::any ratio;
    std::any documentValue;
    std::any inAcceptFlow;
    std::any ranges;
    std::optional<std::function<void()>> onDispose;
    std::any range;
    std::any options;
    std::any description;
    std::any className;
    std::any zIndex;
    std::function<void()> cb;
};

// 对位 inlineCompletions/browser/model/inlineCompletionsModel.ts :1220 interface Repro
struct Repro
{
    QString documentValue;
    std::any inlineCompletion;
};

// 对位 inlineCompletions/browser/model/inlineCompletionsModel.ts :1232 function getSecondaryEdits
inline std::any getSecondaryEdits() { return {}; }

// 对位 inlineCompletions/browser/model/inlineCompletionsModel.ts :1268 class FadeoutDecoration
class FadeoutDecoration
{
public:
    std::any editor;
    std::any ranges;
    std::optional<std::function<void()>> onDispose;
    std::any range;
    std::any options;
    std::any description;
    std::any className;
    std::any zIndex;
};

// 对位 inlineCompletions/browser/model/inlineCompletionsModel.ts :1301 function isSuggestionInViewport
inline std::any isSuggestionInViewport() { return {}; }

// 对位 inlineCompletions/browser/model/inlineCompletionsModel.ts :1328 class DisposableCallback
template <typename T> class DisposableCallback
{
public:
    std::function<void()> cb;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_inlineCompletionsModel
