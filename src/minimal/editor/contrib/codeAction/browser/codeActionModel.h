// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/codeAction/browser/codeActionModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::codeAction_browser_codeActionModel {

class CodeActionOracle;
class CodeActionModel;

// 对位 codeAction/browser/codeActionModel.ts :26 const SUPPORTED_CODE_ACTIONS
inline const std::any SUPPORTED_CODE_ACTIONS{};

// 对位 codeAction/browser/codeActionModel.ts :28 const APPLY_FIX_ALL_COMMAND_ID
inline const std::any APPLY_FIX_ALL_COMMAND_ID{};

// 对位 codeAction/browser/codeActionModel.ts :35 class CodeActionOracle
class CodeActionOracle
{
public:
    std::any editor;
    std::any markerService;
    std::function<void()> signalChange;
    std::any delay;
    std::any actions;
    std::any trigger;
    std::any position;
    std::any cancellablePromise;
    std::any allActions;
    std::any validActions;
    std::function<void()> dispose;
    std::any documentation;
    std::any hasAutoFix;
    std::any hasAIFix;
    std::any allAIFixes;
    std::any state;
    std::any supportedCodeActions;
    std::any codeActionsDisposable;
    std::any registry;
    std::any contextKeyService;
    std::optional<std::any> progressService;
    std::optional<std::any> configurationService;
    std::any type;
    std::any triggerAction;
    std::any filter;
    std::any autoApply;
    std::any context;
};

// 对位 codeAction/browser/codeActionModel.ts :115 namespace CodeActionsState
struct CodeActionsState
{ // 对位 namespace CodeActionsState
    static std::any enum_;
    static std::any Empty;
};

// 对位 codeAction/browser/codeActionModel.ts :158 class CodeActionModel
class CodeActionModel
{
public:
    std::any state;
    std::any supportedCodeActions;
    std::any codeActionsDisposable;
    std::any editor;
    std::any registry;
    std::any markerService;
    std::any contextKeyService;
    std::optional<std::any> progressService;
    std::optional<std::any> configurationService;
    std::any type;
    std::any triggerAction;
    std::any filter;
    std::any autoApply;
    std::any context;
};

} // namespace nextpilot::plotscope::editor::codeAction_browser_codeActionModel
