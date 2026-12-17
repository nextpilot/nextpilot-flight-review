// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/provideInlineCompletions.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_provideInlineCompletions {

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :632 enum InlineCompletionEditorType
enum class InlineCompletionEditorType
{
};

struct IInlineCompletionProviderResult;
struct IInlineSuggestDataActionEdit;
struct IInlineSuggestDataActionJumpTo;
class InlineSuggestData;
class InlineSuggestionsPerformance;
struct SnippetInfo;
class InlineSuggestionList;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :36 type InlineCompletionContextWithoutUuid
using InlineCompletionContextWithoutUuid = std::any;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :38 function provideInlineCompletions
inline std::any provideInlineCompletions() { return {}; }

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :151 function runWhenCancelled
inline std::any runWhenCancelled() { return {}; }

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :164 interface IInlineCompletionProviderResult
struct IInlineCompletionProviderResult
{
    std::any contextWithUuid;
    std::any lists;
};

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :281 type InlineSuggestSku
using InlineSuggestSku = std::any;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :283 type InlineSuggestRequestInfo
using InlineSuggestRequestInfo = std::any;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :294 type InlineSuggestProviderRequestInfo
using InlineSuggestProviderRequestInfo = std::any;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :299 type PartialAcceptance
using PartialAcceptance = std::any;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :305 type RenameInfo
using RenameInfo = std::any;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :313 type InlineSuggestViewData
using InlineSuggestViewData = std::any;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :319 type IInlineSuggestDataAction
using IInlineSuggestDataAction = std::any;

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :321 interface IInlineSuggestDataActionEdit
struct IInlineSuggestDataActionEdit
{
    std::any kind;
    std::any range;
    QString insertText;
    std::any snippetInfo;
    std::any uri;
    std::any alternativeAction;
};

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :330 interface IInlineSuggestDataActionJumpTo
struct IInlineSuggestDataActionJumpTo
{
    std::any kind;
    std::any position;
    std::any uri;
};

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :336 class InlineSuggestData
class InlineSuggestData
{
public:
    std::any insertText;
    std::any range;
    std::any isInlineEdit;
    std::function<void()> provideInlineCompletions;
    std::function<void()> disposeInlineCompletions;
    std::any triggerKind;
    std::any selectedSuggestionInfo;
    std::any requestUuid;
    std::any earliestShownDateTime;
    std::any includeInlineCompletions;
    std::any includeInlineEdits;
    std::any requestIssuedDateTime;
    std::any startTime;
    std::any sku;
    std::any editorType;
    std::any languageId;
    std::any availableProviders;
    std::any reason;
    std::any typingInterval;
    std::any typingIntervalCharacterCount;
    std::any endTime;
    std::any timeUntilShown;
    std::any timeUntilActuallyShown;
    std::any showStartTime;
    std::any shownDuration;
    std::any showUncollapsedStartTime;
    std::any showUncollapsedDuration;
    std::any notShownReason;
    std::any viewData;
    std::any lastSetEndOfLifeReason;
    std::any partiallyAcceptedSinceOriginal;
    std::any renameInfo;
    std::any editKind;
    std::any action;
    std::any hint;
    std::any additionalTextEdits;
    std::any sourceInlineCompletion;
    std::any source;
    std::any context;
    std::any supportsRename;
    std::any requestInfo;
    std::any providerRequestInfo;
    std::any correlationId;
    std::any partiallyAccepted;
    std::any partiallyAcceptedCountSinceOriginal;
    std::any partiallyAcceptedRatioSinceOriginal;
    std::any partiallyAcceptedCharactersSinceOriginal;
    std::any shown;
    std::any shownDurationUncollapsed;
    std::any preceeded;
    std::any timeUntilProviderRequest;
    std::any timeUntilProviderResponse;
    std::any requestReason;
    std::any viewKind;
    std::any performanceMarkers;
    std::any renameCreated;
    std::any renameDuration;
    std::any renameTimedOut;
    std::any renameDroppedOtherEdits;
    std::any renameDroppedRenameEdits;
    std::any skuPlan;
    std::any skuType;
    std::vector<std::any> markers;
    QString snippet;
    std::any inlineSuggestions;
    std::any inlineSuggestionsData;
    std::any provider;
};

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :606 class InlineSuggestionsPerformance
class InlineSuggestionsPerformance
{
public:
    std::vector<std::any> markers;
};

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :626 interface SnippetInfo
struct SnippetInfo
{
    QString snippet;
    std::any range;
};

// 对位 inlineCompletions/browser/model/provideInlineCompletions.ts :642 class InlineSuggestionList
class InlineSuggestionList
{
public:
    std::any inlineSuggestions;
    std::any inlineSuggestionsData;
    std::any provider;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_provideInlineCompletions
