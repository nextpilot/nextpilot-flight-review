// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/services/bulkEditService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::services_bulkEditService {

class ResourceEdit;
class ResourceTextEdit;
class ResourceFileEdit;
struct IBulkEditOptions;
struct IBulkEditResult;
struct IBulkEditService;

// 对位 services/bulkEditService.ts :17 const IBulkEditService
inline const std::any IBulkEditService{};

// 对位 services/bulkEditService.ts :19 class ResourceEdit
class ResourceEdit
{
public:
    // 行为由对位基准承载
};

// 对位 services/bulkEditService.ts :38 class ResourceTextEdit
class ResourceTextEdit
{
public:
    std::any resource;
    std::any textEdit;
    std::any versionId;
    std::optional<std::any> metadata;
};

// 对位 services/bulkEditService.ts :67 class ResourceFileEdit
class ResourceFileEdit
{
public:
    std::any oldResource;
    std::any newResource;
    std::any options;
    std::optional<std::any> metadata;
};

// 对位 services/bulkEditService.ts :96 interface IBulkEditOptions
struct IBulkEditOptions
{
    std::optional<std::any> editor;
    std::optional<std::any> progress;
    std::optional<std::any> token;
    std::optional<bool> showPreview;
    std::optional<QString> label;
    std::optional<QString> code;
    std::optional<QString> quotableLabel;
    std::optional<std::any> undoRedoSource;
    std::optional<double> undoRedoGroupId;
    std::optional<bool> confirmBeforeUndo;
    std::optional<bool> respectAutoSaveConfig;
    std::optional<std::any> reason;
};

// 对位 services/bulkEditService.ts :111 interface IBulkEditResult
struct IBulkEditResult
{
    QString ariaSummary;
    bool isApplied;
};

// 对位 services/bulkEditService.ts :116 type IBulkEditPreviewHandler
using IBulkEditPreviewHandler = std::function<void()>;

} // namespace nextpilot::plotscope::editor::services_bulkEditService
