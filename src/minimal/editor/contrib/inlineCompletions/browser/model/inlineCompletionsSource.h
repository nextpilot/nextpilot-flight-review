// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/inlineCompletionsSource.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_inlineCompletionsSource {

class InlineCompletionsSource;
class UpdateRequest;
class RequestResponseData;
class UpdateOperation;
class InlineCompletionsState;

// 对位 inlineCompletions/browser/model/inlineCompletionsSource.ts :42 class InlineCompletionsSource
class InlineCompletionsSource
{
public:
    std::function<void()> initial;
    std::any inlineCompletions;
    std::any suggestWidgetInlineCompletions;
    std::function<void()> disposeFinal;
    std::any changeTracker;
    std::function<void()> update;
    std::any renameProcessor;
    std::any dataChannelTelemetryService;
    std::any completionsEnabled;
    std::any textModel;
    std::any versionId;
    std::any debounceValue;
    std::any cursorPosition;
    std::any completionsEnablementSetting;
    std::any providers;
    std::any providersLabel;
    std::any context;
    std::any activeInlineCompletion;
    std::any withDebounce;
    std::any userJumpedToActiveCompletion;
    std::any requestInfo;
    std::any sourceId;
    std::any kind;
    std::any modelUri;
    std::any modelVersion;
    std::any time;
    std::any provider;
    std::any insertText;
    std::any range;
    std::any additionalTextEdits;
    std::any uri;
    std::any command;
    std::any gutterMenuLinkAction;
    std::any shownCommand;
    std::any completeBracketPairs;
    std::any isInlineEdit;
    std::any showInlineEditMenu;
    std::any showRange;
    std::any warning;
    std::any hint;
    std::any supportsRename;
    std::any correlationId;
    std::any jumpToPosition;
    std::any $providerId;
    std::any requestResponseInfo;
    std::any opportunityId;
    std::any noSuggestionReason;
    std::any extensionId;
    std::any extensionVersion;
    std::any groupId;
    std::any shown;
    std::any skuPlan;
    std::any skuType;
    std::any editorType;
    std::any requestReason;
    std::any typingInterval;
    std::any typingIntervalCharacterCount;
    std::any languageId;
    std::any selectedSuggestionInfo;
    std::any availableProviders;
    std::any timeUntilProviderRequest;
    std::any timeUntilProviderResponse;
    std::any viewKind;
    std::any preceeded;
    std::any superseded;
    std::any reason;
    std::any acceptedAlternativeAction;
    std::any shownDuration;
    std::any shownDurationUncollapsed;
    std::any timeUntilShown;
    std::any partiallyAccepted;
    std::any partiallyAcceptedCountSinceOriginal;
    std::any partiallyAcceptedRatioSinceOriginal;
    std::any partiallyAcceptedCharactersSinceOriginal;
    std::any cursorColumnDistance;
    std::any cursorLineDistance;
    std::any lineCountOriginal;
    std::any lineCountModified;
    std::any characterCountOriginal;
    std::any characterCountModified;
    std::any disjointReplacements;
    std::any sameShapeReplacements;
    std::any longDistanceHintVisible;
    std::any longDistanceHintDistance;
    std::any isForAnotherDocument;
    std::any notShownReason;
    std::any renameCreated;
    std::any renameDuration;
    std::any renameTimedOut;
    std::any renameDroppedOtherEdits;
    std::any renameDroppedRenameEdits;
    std::any performanceMarkers;
    std::any editKind;
    std::any position;
    std::any requestUuid;
    std::any request;
    std::any cancellationTokenSource;
    std::any promise;
    std::function<void()> dispose;
};

// 对位 inlineCompletions/browser/model/inlineCompletionsSource.ts :568 class UpdateRequest
class UpdateRequest
{
public:
    std::any position;
    std::any context;
    std::any versionId;
    std::any providers;
};

// 对位 inlineCompletions/browser/model/inlineCompletionsSource.ts :591 class RequestResponseData
class RequestResponseData
{
public:
    std::any requestUuid;
    std::any noSuggestionReason;
    std::any context;
    std::any requestInfo;
    std::any providers;
};

// 对位 inlineCompletions/browser/model/inlineCompletionsSource.ts :619 class UpdateOperation
class UpdateOperation
{
public:
    std::any request;
    std::any cancellationTokenSource;
    std::any promise;
};

// 对位 inlineCompletions/browser/model/inlineCompletionsSource.ts :632 class InlineCompletionsState
class InlineCompletionsState
{
public:
    std::any inlineCompletions;
    std::any request;
    std::function<void()> dispose;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_inlineCompletionsSource
