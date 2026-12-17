// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/model/renameSymbolProcessor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_renameSymbolProcessor {

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :35 enum RenameKind
enum class RenameKind
{
};

class RenameInferenceEngine;
class EditorState;
class RenameSymbolRunnable;
class RenameSymbolProcessor;

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :52 namespace PrepareNesRenameResult
struct PrepareNesRenameResult
{ // 对位 namespace PrepareNesRenameResult
};

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :72 type TextChange
using TextChange = std::any;

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :77 type RenameGroup
using RenameGroup = std::any;

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :82 type RenameEdits
using RenameEdits = std::vector<std::any>;

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :87 class RenameInferenceEngine
class RenameInferenceEngine
{
public:
    std::any renames;
    std::any others;
    std::any type;
    std::any range;
    std::any editor;
    std::any versionId;
    std::any commandService;
    QString requestUuid;
    std::any textModel;
    std::any state;
    std::any cancellationTokenSource;
    std::any promise;
    std::any result;
    std::any renameRunnable;
    std::any createdRename;
    std::any duration;
    std::any droppedOtherEdits;
    std::any droppedRenameEdits;
    std::any nes;
    std::any providerId;
    std::any languageId;
    std::any correlationId;
    std::any id;
    std::any title;
    std::any arguments;
    std::any label;
    std::any icon;
    std::any count;
    std::any kind;
    std::any insertText;
    std::any snippetInfo;
    std::any uri;
    std::any onOldState;
    std::any timedOut;
};

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :307 class EditorState
class EditorState
{
public:
    std::any editor;
    std::any versionId;
};

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :335 class RenameSymbolRunnable
class RenameSymbolRunnable
{
public:
    std::any commandService;
    QString requestUuid;
    std::any textModel;
    std::any state;
    std::any cancellationTokenSource;
    std::any promise;
    std::any result;
};

// 对位 inlineCompletions/browser/model/renameSymbolProcessor.ts :421 class RenameSymbolProcessor
class RenameSymbolProcessor
{
public:
    std::any renameRunnable;
    std::any createdRename;
    std::any duration;
    std::any droppedOtherEdits;
    std::any droppedRenameEdits;
    std::any nes;
    std::any requestUuid;
    std::any providerId;
    std::any languageId;
    std::any correlationId;
    std::any id;
    std::any title;
    std::any arguments;
    std::any label;
    std::any icon;
    std::any count;
    std::any kind;
    std::any range;
    std::any insertText;
    std::any snippetInfo;
    std::any uri;
    std::any onOldState;
    std::any timedOut;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_model_renameSymbolProcessor
