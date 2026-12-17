// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/standaloneCodeEditor.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_standaloneCodeEditor {

struct IActionDescriptor;
struct IGlobalEditorOptions;
struct IStandaloneEditorConstructionOptions;
struct IStandaloneDiffEditorConstructionOptions;
struct IStandaloneCodeEditor;
struct IStandaloneDiffEditor;
class StandaloneCodeEditor;
class StandaloneEditor;
class StandaloneDiffEditor2;

// 对位 browser/standaloneCodeEditor.ts :52 interface IActionDescriptor
struct IActionDescriptor
{
    QString id;
    QString label;
    std::optional<QString> precondition;
    std::optional<std::vector<double>> keybindings;
    std::optional<QString> keybindingContext;
    std::optional<QString> contextMenuGroupId;
    std::optional<double> contextMenuOrder;
};

// 对位 browser/standaloneCodeEditor.ts :97 interface IGlobalEditorOptions
struct IGlobalEditorOptions
{
    std::optional<double> tabSize;
    std::optional<bool> insertSpaces;
    std::optional<bool> detectIndentation;
    std::optional<bool> trimAutoWhitespace;
    std::optional<bool> largeFileOptimizations;
    std::optional<QString> wordBasedSuggestions;
    std::optional<bool> wordBasedSuggestionsOnlySameLanguage;
    std::optional<bool> stablePeek;
    std::optional<double> maxTokenizationLineLength;
    std::optional<QString> theme;
    std::optional<bool> autoDetectHighContrast;
};

// 对位 browser/standaloneCodeEditor.ts :170 interface IStandaloneEditorConstructionOptions
struct IStandaloneEditorConstructionOptions
{
    std::optional<std::any> model;
    std::optional<QString> value;
    std::optional<QString> language;
    std::optional<QString> theme;
    std::optional<bool> autoDetectHighContrast;
    std::optional<QString> accessibilityHelpUrl;
    std::optional<std::any> ariaContainerElement;
};

// 对位 browser/standaloneCodeEditor.ts :215 interface IStandaloneDiffEditorConstructionOptions
struct IStandaloneDiffEditorConstructionOptions
{
    std::optional<QString> theme;
    std::optional<bool> autoDetectHighContrast;
};

// 对位 browser/standaloneCodeEditor.ts :231 interface IStandaloneCodeEditor
struct IStandaloneCodeEditor
{
};

// 对位 browser/standaloneCodeEditor.ts :238 interface IStandaloneDiffEditor
struct IStandaloneDiffEditor
{
};

// 对位 browser/standaloneCodeEditor.ts :270 function applyStandaloneMarkdownImagesDefault
inline std::any applyStandaloneMarkdownImagesDefault() { return {}; }

// 对位 browser/standaloneCodeEditor.ts :280 class StandaloneCodeEditor
class StandaloneCodeEditor
{
public:
    std::any standaloneKeybindingService;
    std::any domElement;
    std::any options;
    std::any command;
    std::any id;
    std::any title;
    std::any when;
    std::any group;
    std::any order;
    std::any configurationService;
    std::any standaloneThemeService;
    bool ownsModel;
    std::any oldModelUrl;
    std::any newModelUrl;
};

// 对位 browser/standaloneCodeEditor.ts :430 class StandaloneEditor
class StandaloneEditor
{
public:
    std::any configurationService;
    std::any standaloneThemeService;
    bool ownsModel;
    std::any domElement;
    std::any options;
    std::any oldModelUrl;
    std::any newModelUrl;
};

// 对位 browser/standaloneCodeEditor.ts :514 class StandaloneDiffEditor2
class StandaloneDiffEditor2
{
public:
    std::any configurationService;
    std::any standaloneThemeService;
    std::any domElement;
    std::any options;
};

// 对位 browser/standaloneCodeEditor.ts :600 function createTextModel
inline std::any createTextModel() { return {}; }

} // namespace nextpilot::plotscope::editor::browser_standaloneCodeEditor
