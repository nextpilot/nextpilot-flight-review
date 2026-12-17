// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/services/renameSymbolTrackerService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::services_renameSymbolTrackerService {

struct ITrackedWord;
struct IRenameSymbolTrackerService;
class NullRenameSymbolTrackerService;

// 对位 services/renameSymbolTrackerService.ts :12 const IRenameSymbolTrackerService
inline const std::any IRenameSymbolTrackerService{};

// 对位 services/renameSymbolTrackerService.ts :17 interface ITrackedWord
struct ITrackedWord
{
    std::any model;
    QString originalWord;
    std::any originalPosition;
    std::any originalRange;
    QString currentWord;
    std::any currentRange;
};

// 对位 services/renameSymbolTrackerService.ts :53 class NullRenameSymbolTrackerService
class NullRenameSymbolTrackerService
{
public:
    std::any trackedWord;
};

} // namespace nextpilot::plotscope::editor::services_renameSymbolTrackerService
