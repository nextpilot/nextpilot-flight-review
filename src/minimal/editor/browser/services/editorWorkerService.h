// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/services/editorWorkerService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::services_editorWorkerService {

class EditorWorkerService;
class WordBasedCompletionItemProvider;
class WorkerManager;
template <typename T> class SynchronousWorkerClient;
struct IEditorWorkerClient;
class EditorWorkerClient;

// 对位 services/editorWorkerService.ts :58 class EditorWorkerService
class EditorWorkerService
{
public:
    std::function<void()> esmModuleLocation;
    std::function<void()> esmModuleLocationBundler;
    std::any label;
    std::any modelService;
    std::any workerManager;
    std::any logService;
    std::any provideLinks;
    std::any identical;
    std::any quitEarly;
    std::any validity;
    std::any fallback;
    std::any changes;
    std::any moves;
    std::any configurationService;
    std::any languageConfigurationService;
    std::any languageFeaturesService;
    std::optional<QString> wordBasedSuggestions;
    std::any duration;
    std::any suggestions;
    std::any kind;
    std::any insertText;
    std::any range;
    std::any webWorkerService;
    std::any editorWorkerClient;
    double lastWorkerUsedTime;
    std::any workerDescriptor;
    std::any instance;
    std::any proxy;
    bool keepIdleModels;
    std::any worker;
    std::any modelManager;
    std::any workerDescriptorOrWorker;
    std::function<void()> $fhr;
};

// 对位 services/editorWorkerService.ts :257 class WordBasedCompletionItemProvider
class WordBasedCompletionItemProvider
{
public:
    std::any workerManager;
    std::any configurationService;
    std::any modelService;
    std::any languageConfigurationService;
    std::any logService;
    std::any languageFeaturesService;
    std::optional<QString> wordBasedSuggestions;
    std::any duration;
    std::any suggestions;
    std::any kind;
    std::any label;
    std::any insertText;
    std::any range;
    std::any webWorkerService;
    std::any editorWorkerClient;
    double lastWorkerUsedTime;
    std::any workerDescriptor;
    std::any instance;
    std::any proxy;
    bool keepIdleModels;
    std::any worker;
    std::any modelManager;
    std::any workerDescriptorOrWorker;
    std::function<void()> $fhr;
};

// 对位 services/editorWorkerService.ts :346 class WorkerManager
class WorkerManager
{
public:
    std::any modelService;
    std::any webWorkerService;
    std::any editorWorkerClient;
    double lastWorkerUsedTime;
    std::any workerDescriptor;
    std::any instance;
    std::any proxy;
    bool keepIdleModels;
    std::any worker;
    std::any modelManager;
    std::any workerDescriptorOrWorker;
    std::function<void()> $fhr;
};

// 对位 services/editorWorkerService.ts :424 class SynchronousWorkerClient
template <typename T> class SynchronousWorkerClient
{
public:
    std::any instance;
    std::any proxy;
};

// 对位 services/editorWorkerService.ts :446 interface IEditorWorkerClient
struct IEditorWorkerClient
{
};

// 对位 services/editorWorkerService.ts :450 class EditorWorkerClient
class EditorWorkerClient
{
public:
    std::any modelService;
    std::any webWorkerService;
    bool keepIdleModels;
    std::any worker;
    std::any modelManager;
    std::any workerDescriptorOrWorker;
    std::function<void()> $fhr;
};

} // namespace nextpilot::plotscope::editor::services_editorWorkerService
