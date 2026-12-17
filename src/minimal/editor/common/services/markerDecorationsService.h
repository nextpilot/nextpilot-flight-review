// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/markerDecorationsService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::markerDecorationsService {

class MarkerDecorationsService;
class MarkerDecorations;

// 对位 markerDecorationsService.ts :24 class MarkerDecorationsService
class MarkerDecorationsService
{
public:
    std::any onDidChangeMarker;
    std::any onDidChangeMarkerLimit;
    std::any isMarkerLimitExceeded;
    std::any isMarkersSourceTruncated;
    std::any isMarkersTruncated;
    std::any model;
    std::any range;
    std::any options;
    std::any color;
    std::any position;
    std::any description;
    std::any stickiness;
    std::any showIfCollapsed;
    std::any overviewRuler;
};

// 对位 markerDecorationsService.ts :146 class MarkerDecorations
class MarkerDecorations
{
public:
    std::any isMarkerLimitExceeded;
    std::any isMarkersSourceTruncated;
    std::any isMarkersTruncated;
    std::any model;
    std::any range;
    std::any options;
    std::any color;
    std::any position;
    std::any description;
    std::any stickiness;
    std::any showIfCollapsed;
    std::any overviewRuler;
};

} // namespace nextpilot::plotscope::editor::markerDecorationsService
