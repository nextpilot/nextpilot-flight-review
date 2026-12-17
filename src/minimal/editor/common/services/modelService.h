// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/modelService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::modelService {

class ModelData;
struct IRawEditorConfig;
struct IRawConfig;
class DisposedModelInfo;
class ModelService;
struct ITextModelSHA1Computer;
class DefaultModelSHA1Computer;

// 对位 modelService.ts :34 class ModelData
class ModelData
{
public:
    std::any model;
    std::function<void()> onWillDispose;
    std::function<void()> onDidChangeLanguage;
};

// 对位 modelService.ts :53 interface IRawEditorConfig
struct IRawEditorConfig
{
    std::optional<std::any> tabSize;
    std::optional<std::any> indentSize;
    std::optional<std::any> insertSpaces;
    std::optional<std::any> detectIndentation;
    std::optional<std::any> trimAutoWhitespace;
    std::optional<std::any> creationOptions;
    std::optional<std::any> largeFileOptimizations;
    std::optional<std::any> bracketPairColorization;
};

// 对位 modelService.ts :64 interface IRawConfig
struct IRawConfig
{
    std::optional<std::any> eol;
    std::optional<std::any> editor;
};

// 对位 modelService.ts :71 class DisposedModelInfo
class DisposedModelInfo
{
public:
    std::any uri;
    std::any initialUndoRedoSnapshot;
    std::any time;
    std::any sharesUndoRedoStack;
    std::any heapSize;
    std::any sha1;
    std::any versionId;
    std::any alternativeVersionId;
};

// 对位 modelService.ts :84 class ModelService
class ModelService
{
public:
    std::any serviceBrand;
    std::any onModelAdded;
    std::any onModelRemoved;
    std::any modelCreationOptionsByLanguageAndResource;
    std::any models;
    std::any disposedModels;
    double disposedModelsHeapSize;
    std::any enabled;
    std::any independentColorPoolPerBracketType;
    std::any isForSimpleWidget;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any detectIndentation;
    std::any defaultEOL;
    std::any trimAutoWhitespace;
    std::any largeFileOptimizations;
    std::any bracketColorizationOptions;
};

// 对位 modelService.ts :568 interface ITextModelSHA1Computer
struct ITextModelSHA1Computer
{
};

// 对位 modelService.ts :573 class DefaultModelSHA1Computer
class DefaultModelSHA1Computer
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::modelService
