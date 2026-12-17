// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewModel/overviewZoneManager.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewModel_overviewZoneManager {

// 对位 viewModel/overviewZoneManager.ts :6 const enum Constants
enum class Constants
{
    MINIMUM_HEIGHT = 4,
};

class ColorZone;
class OverviewRulerZone;
class OverviewZoneManager;

// 对位 viewModel/overviewZoneManager.ts :10 class ColorZone
class ColorZone
{
public:
    std::any colorZoneBrand;
    double from;
    double to;
    double colorId;
};

// 对位 viewModel/overviewZoneManager.ts :37 class OverviewRulerZone
class OverviewRulerZone
{
public:
    std::any overviewRulerZoneBrand;
    double startLineNumber;
    double endLineNumber;
    double heightInLines;
    QString color;
    std::any colorZone;
};

// 对位 viewModel/overviewZoneManager.ts :85 class OverviewZoneManager
class OverviewZoneManager
{
public:
    std::function<void()> getVerticalOffsetForLine;
    std::vector<std::any> zones;
    bool colorZonesInvalid;
    double lineHeight;
    double domWidth;
    double domHeight;
    double outerHeight;
    double pixelRatio;
    double lastAssignedId;
    std::any color2Id;
    std::vector<QString> id2Color;
};

} // namespace nextpilot::plotscope::editor::viewModel_overviewZoneManager
