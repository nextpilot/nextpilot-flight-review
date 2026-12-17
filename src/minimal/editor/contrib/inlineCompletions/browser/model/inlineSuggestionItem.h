// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/inlineSuggestionItem.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_inlineSuggestionItem {

struct IInlineSuggestionActionEdit;
struct IInlineSuggestionActionJumpTo;
class InlineSuggestionItemBase;
class InlineSuggestionIdentity;
class InlineSuggestHint;
class InlineCompletionItem;
class InlineEditItem;
class SingleUpdatedNextEdit;

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :31 type InlineSuggestionItem
using InlineSuggestionItem = std::any;

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :47 type InlineSuggestionAction
using InlineSuggestionAction = std::any;

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :49 interface IInlineSuggestionActionEdit
struct IInlineSuggestionActionEdit
{
    std::any kind;
    std::any textReplacement;
    std::any snippetInfo;
    std::any stringEdit;
    std::any target;
    std::any alternativeAction;
};

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :58 interface IInlineSuggestionActionJumpTo
struct IInlineSuggestionActionJumpTo
{
    std::any kind;
    std::any position;
    double offset;
    std::any target;
};

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :77 class InlineSuggestionItemBase
class InlineSuggestionItemBase
{
public:
    std::any data;
    std::any identity;
    std::any hint;
    std::any originalTextRef;
    std::any onDispose;
    std::any range;
    std::any content;
    std::any style;
    std::any textModel;
    std::any action;
    std::any edit;
    std::any trimmedEdit;
    std::any textEdit;
    std::any originalRange;
    std::any snippetInfo;
    std::any additionalTextEdits;
    std::any displayLocation;
    std::any kind;
    std::any textReplacement;
    std::any stringEdit;
    std::any alternativeAction;
    std::any target;
    std::any newText;
    std::any insertText;
    std::any uri;
    std::any shouldDiffEdit;
    std::any position;
    std::any offset;
    std::any edits;
    std::any inlineEditModelVersion;
    std::any ignoreTrimWhitespace;
    std::any computeMoves;
    std::any extendToSubwords;
    std::any maxComputationTimeMs;
    std::any replacedText;
    std::any trimmedNewText;
    std::any prefixLength;
    std::any suffixLength;
    std::any lastChangeUpdatedEdit;
};

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :200 class InlineSuggestionIdentity
class InlineSuggestionIdentity
{
public:
    std::any onDispose;
};

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :229 class InlineSuggestHint
class InlineSuggestHint
{
public:
    std::any range;
    std::any content;
    std::any style;
};

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :262 class InlineCompletionItem
class InlineCompletionItem
{
public:
    std::any data;
    std::any textModel;
    std::any action;
    std::any edit;
    std::any trimmedEdit;
    std::any textEdit;
    std::any originalRange;
    std::any snippetInfo;
    std::any additionalTextEdits;
    std::any identity;
    std::any displayLocation;
    std::any originalTextRef;
    std::any kind;
    std::any textReplacement;
    std::any stringEdit;
    std::any alternativeAction;
    std::any target;
    std::any range;
    std::any newText;
    std::any insertText;
    std::any uri;
    std::any shouldDiffEdit;
    std::any position;
    std::any offset;
    std::any edits;
    std::any hint;
    std::any inlineEditModelVersion;
    std::any ignoreTrimWhitespace;
    std::any computeMoves;
    std::any extendToSubwords;
    std::any maxComputationTimeMs;
    std::any replacedText;
    std::any trimmedNewText;
    std::any prefixLength;
    std::any suffixLength;
    std::any lastChangeUpdatedEdit;
};

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :393 class InlineEditItem
class InlineEditItem
{
public:
    std::any textModel;
    std::any range;
    std::any newText;
    std::any kind;
    std::any snippetInfo;
    std::any insertText;
    std::any uri;
    std::any alternativeAction;
    std::any data;
    std::any shouldDiffEdit;
    std::any stringEdit;
    std::any textReplacement;
    std::any target;
    std::any position;
    std::any offset;
    std::vector<std::any> additionalTextEdits;
    std::any action;
    std::any identity;
    std::any edits;
    std::any hint;
    std::any inlineEditModelVersion;
    std::any originalTextRef;
    std::any ignoreTrimWhitespace;
    std::any computeMoves;
    std::any extendToSubwords;
    std::any maxComputationTimeMs;
    std::any edit;
    std::any replacedText;
    std::any trimmedNewText;
    std::any prefixLength;
    std::any suffixLength;
    std::any lastChangeUpdatedEdit;
};

// 对位 inlineCompletions/browser/model/inlineSuggestionItem.ts :651 class SingleUpdatedNextEdit
class SingleUpdatedNextEdit
{
public:
    std::any edit;
    std::any replacedText;
    std::any trimmedNewText;
    std::any prefixLength;
    std::any suffixLength;
    std::any lastChangeUpdatedEdit;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_inlineSuggestionItem
