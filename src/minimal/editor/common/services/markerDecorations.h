// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/markerDecorations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::markerDecorations {

struct IMarkerLimit;
struct IMarkerDecorationsService;

// 对位 markerDecorations.ts :14 const IMarkerDecorationsService
inline const std::any IMarkerDecorationsService{};

// 对位 markerDecorations.ts :16 interface IMarkerLimit
struct IMarkerLimit
{
    bool isMarkersSourceTruncated;
    std::any isMarkersTruncated;
};

} // namespace nextpilot::plotscope::editor::markerDecorations
