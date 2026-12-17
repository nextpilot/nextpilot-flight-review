// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/gotoError/browser/markerNavigationService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gotoError_browser_markerNavigationService {

class MarkerCoordinate;
class MarkerList;
struct IMarkerNavigationService;
struct IMarkerListProvider;
class MarkerNavigationService;

// 对位 gotoError/browser/markerNavigationService.ts :21 class MarkerCoordinate
class MarkerCoordinate
{
public:
    std::any marker;
    std::any index;
    double total;
};

// 对位 gotoError/browser/markerNavigationService.ts :29 class MarkerList
class MarkerList
{
public:
    std::any onDidChange;
    std::optional<std::function<void()>> resourceFilter;
    std::vector<std::any> markers;
    std::any nextIdx;
    std::any resource;
    std::any severities;
    std::any serviceBrand;
};

// 对位 gotoError/browser/markerNavigationService.ts :214 const IMarkerNavigationService
inline const std::any IMarkerNavigationService{};

// 对位 gotoError/browser/markerNavigationService.ts :222 interface IMarkerListProvider
struct IMarkerListProvider
{
};

// 对位 gotoError/browser/markerNavigationService.ts :226 class MarkerNavigationService
class MarkerNavigationService
{
public:
    std::any serviceBrand;
};

} // namespace nextpilot::plotscope::editor::gotoError_browser_markerNavigationService
