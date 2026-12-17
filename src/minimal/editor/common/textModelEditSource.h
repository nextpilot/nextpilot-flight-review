// 本文件对位 VSCode 1.148.0 src/vs/editor/common/textModelEditSource.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModelEditSource {

class TextModelEditSource;
class EditDeltaInfo;
struct EditSuggestionId;

// 对位 textModelEditSource.ts :17 class TextModelEditSource
class TextModelEditSource
{
public:
    std::any metadata;
    std::any privateCtorGuard;
    std::any metadataT;
    std::any source;
    std::any name;
    std::function<void()> rename;
    std::any modelId;
    std::optional<QString> autoTier;
    std::optional<QString> fusionModel;
    std::any sessionId;
    std::any requestId;
    QString languageId;
    std::any mode;
    std::any extensionId;
    std::any codeBlockSuggestionId;
    std::optional<std::any> origin;
    std::optional<QString> harness;
    std::optional<QString> agentSessionId;
    std::optional<QString> chatSessionId;
    std::any $modelId;
    std::any $autoTier;
    std::any $fusionModel;
    std::any $extensionId;
    std::any $extensionVersion;
    std::any $harness;
    std::any $origin;
    std::any $$languageId;
    std::any $$sessionId;
    std::any $$requestId;
    std::any $$mode;
    std::any $$codeBlockSuggestionId;
    std::function<void()> chatUndoEdits;
    std::function<void()> chatReset;
    std::any $nes;
    std::any $$correlationId;
    std::any $$requestUuid;
    std::any type;
    std::function<void()> reloadFromDisk;
    std::any kind;
    std::any detailedSource;
    std::function<void()> setValue;
    std::function<void()> eolChange;
    std::function<void()> applyEdits;
    std::function<void()> snippet;
    std::function<void()> suggest;
    std::function<void()> codeAction;
    std::any $providerId;
    std::any linesAdded;
    std::any linesRemoved;
    std::any charsAdded;
    std::any charsRemoved;
    std::any brand;
};

// 对位 textModelEditSource.ts :75 function isAiEdit
inline std::any isAiEdit() { return {}; }

// 对位 textModelEditSource.ts :86 function isUserEdit
inline std::any isUserEdit() { return {}; }

// 对位 textModelEditSource.ts :94 const EditSources
inline const struct
{ // const 对象 EditSources
    std::any source;
    std::any name;
    std::any rename;
    std::any modelId;
    std::any sessionId;
    std::any requestId;
    std::any languageId;
    std::any mode;
    std::any extensionId;
    std::any codeBlockSuggestionId;
    std::any $modelId;
    std::any $autoTier;
    std::any $fusionModel;
    std::any $extensionId;
    std::any $extensionVersion;
    std::any $harness;
    std::any $origin;
    std::any $$languageId;
    std::any $$sessionId;
    std::any $$requestId;
    std::any $$mode;
    std::any $$codeBlockSuggestionId;
    std::any harness;
    std::any autoTier;
    std::any fusionModel;
    std::any agentSessionId;
    std::any chatSessionId;
    std::any origin;
    std::any chatUndoEdits;
    std::any chatReset;
    std::any $nes;
    std::any $$correlationId;
    std::any $$requestUuid;
    std::any type;
    std::any reloadFromDisk;
    std::any kind;
    std::any detailedSource;
    std::any setValue;
    std::any eolChange;
    std::any applyEdits;
    std::any snippet;
    std::any suggest;
    std::any codeAction;
} EditSources{};

// 对位 textModelEditSource.ts :235 type ITextModelEditSourceMetadata
using ITextModelEditSourceMetadata = std::any;

// 对位 textModelEditSource.ts :248 class EditDeltaInfo
class EditDeltaInfo
{
public:
    std::any linesAdded;
    std::any linesRemoved;
    std::any charsAdded;
    std::any charsRemoved;
};

// 对位 textModelEditSource.ts :289 interface EditSuggestionId
struct EditSuggestionId
{
    std::any brand;
};

} // namespace nextpilot::plotscope::editor::textModelEditSource
