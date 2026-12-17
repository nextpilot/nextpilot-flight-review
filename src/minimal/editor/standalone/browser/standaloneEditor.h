// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/standaloneEditor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_standaloneEditor {

struct ICommandDescriptor;
struct IKeybindingRule;
struct ILinkOpener;
struct ICodeEditorOpener;

// 对位 browser/standaloneEditor.ts :49 function create
inline std::any create() { return {}; }

// 对位 browser/standaloneEditor.ts :59 function onDidCreateEditor
inline std::any onDidCreateEditor() { return {}; }

// 对位 browser/standaloneEditor.ts :70 function onDidCreateDiffEditor
inline std::any onDidCreateDiffEditor() { return {}; }

// 对位 browser/standaloneEditor.ts :80 function getEditors
inline std::any getEditors() { return {}; }

// 对位 browser/standaloneEditor.ts :88 function getDiffEditors
inline std::any getDiffEditors() { return {}; }

// 对位 browser/standaloneEditor.ts :98 function createDiffEditor
inline std::any createDiffEditor() { return {}; }

// 对位 browser/standaloneEditor.ts :103 function createMultiFileDiffEditor
inline std::any createMultiFileDiffEditor() { return {}; }

// 对位 browser/standaloneEditor.ts :111 interface ICommandDescriptor
struct ICommandDescriptor
{
    QString id;
    std::any run;
};

// 对位 browser/standaloneEditor.ts :125 function addCommand
inline std::any addCommand() { return {}; }

// 对位 browser/standaloneEditor.ts :135 function addEditorAction
inline std::any addEditorAction() { return {}; }

// 对位 browser/standaloneEditor.ts :187 interface IKeybindingRule
struct IKeybindingRule
{
    double keybinding;
    std::optional<std::any> command;
    std::optional<std::any> commandArgs;
    std::optional<std::any> when;
};

// 对位 browser/standaloneEditor.ts :197 function addKeybindingRule
inline std::any addKeybindingRule() { return {}; }

// 对位 browser/standaloneEditor.ts :204 function addKeybindingRules
inline std::any addKeybindingRules() { return {}; }

// 对位 browser/standaloneEditor.ts :225 function createModel
inline std::any createModel() { return {}; }

// 对位 browser/standaloneEditor.ts :240 function setModelLanguage
inline std::any setModelLanguage() { return {}; }

// 对位 browser/standaloneEditor.ts :249 function setModelMarkers
inline std::any setModelMarkers() { return {}; }

// 对位 browser/standaloneEditor.ts :259 function removeAllMarkers
inline std::any removeAllMarkers() { return {}; }

// 对位 browser/standaloneEditor.ts :269 function getModelMarkers
inline std::any getModelMarkers() { return {}; }

// 对位 browser/standaloneEditor.ts :278 function onDidChangeMarkers
inline std::any onDidChangeMarkers() { return {}; }

// 对位 browser/standaloneEditor.ts :286 function getModel
inline std::any getModel() { return {}; }

// 对位 browser/standaloneEditor.ts :294 function getModels
inline std::any getModels() { return {}; }

// 对位 browser/standaloneEditor.ts :303 function onDidCreateModel
inline std::any onDidCreateModel() { return {}; }

// 对位 browser/standaloneEditor.ts :312 function onWillDisposeModel
inline std::any onWillDisposeModel() { return {}; }

// 对位 browser/standaloneEditor.ts :321 function onDidChangeModelLanguage
inline std::any onDidChangeModelLanguage() { return {}; }

// 对位 browser/standaloneEditor.ts :335 function createWebWorker
inline std::any createWebWorker() { return {}; }

// 对位 browser/standaloneEditor.ts :342 function colorizeElement
inline std::any colorizeElement() { return {}; }

// 对位 browser/standaloneEditor.ts :353 function colorize
inline std::any colorize() { return {}; }

// 对位 browser/standaloneEditor.ts :363 function colorizeModelLine
inline std::any colorizeModelLine() { return {}; }

// 对位 browser/standaloneEditor.ts :386 function tokenize
inline std::any tokenize() { return {}; }

// 对位 browser/standaloneEditor.ts :407 function defineTheme
inline std::any defineTheme() { return {}; }

// 对位 browser/standaloneEditor.ts :415 function setTheme
inline std::any setTheme() { return {}; }

// 对位 browser/standaloneEditor.ts :423 function remeasureFonts
inline std::any remeasureFonts() { return {}; }

// 对位 browser/standaloneEditor.ts :430 function registerCommand
inline std::any registerCommand() { return {}; }

// 对位 browser/standaloneEditor.ts :434 interface ILinkOpener
struct ILinkOpener
{
};

// 对位 browser/standaloneEditor.ts :444 function registerLinkOpener
inline std::any registerLinkOpener() { return {}; }

// 对位 browser/standaloneEditor.ts :460 interface ICodeEditorOpener
struct ICodeEditorOpener
{
};

// 对位 browser/standaloneEditor.ts :479 function registerEditorOpener
inline std::any registerEditorOpener() { return {}; }

// 对位 browser/standaloneEditor.ts :502 function createMonacoEditorAPI
inline std::any createMonacoEditorAPI() { return {}; }

} // namespace nextpilot::plotscope::editor::browser_standaloneEditor
