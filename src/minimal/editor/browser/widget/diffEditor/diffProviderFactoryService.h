// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/diffProviderFactoryService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_diffProviderFactoryService {

struct IDocumentDiffFactoryOptions;
struct IDiffProviderFactoryService;
class WorkerBasedDiffProviderFactoryService;
class WorkerBasedDocumentDiffProvider;
struct IWorkerBasedDocumentDiffProviderOptions;

// 对位 widget/diffEditor/diffProviderFactoryService.ts :20 const IDiffProviderFactoryService
inline const std::any IDiffProviderFactoryService{};

// 对位 widget/diffEditor/diffProviderFactoryService.ts :22 interface IDocumentDiffFactoryOptions
struct IDocumentDiffFactoryOptions
{
    std::optional<QString> diffAlgorithm;
};

// 对位 widget/diffEditor/diffProviderFactoryService.ts :31 class WorkerBasedDiffProviderFactoryService
class WorkerBasedDiffProviderFactoryService
{
public:
    std::any serviceBrand;
};

// 对位 widget/diffEditor/diffProviderFactoryService.ts :45 class WorkerBasedDocumentDiffProvider
class WorkerBasedDocumentDiffProvider
{
public:
    std::any onDidChange;
    std::any diffAlgorithm;
    std::any diffAlgorithmOnDidChangeSubscription;
    std::any options;
    std::any changes;
    std::any identical;
    std::any quitEarly;
    std::any moves;
    double timeMs;
    bool timedOut;
    double detectedMoves;
    bool ignoreTrimWhitespace;
    QString validity;
    QString fallback;
    std::any owner;
    std::any comment;
};

// 对位 widget/diffEditor/diffProviderFactoryService.ts :211 interface IWorkerBasedDocumentDiffProviderOptions
struct IWorkerBasedDocumentDiffProviderOptions
{
    std::optional<std::any> diffAlgorithm;
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_diffProviderFactoryService
