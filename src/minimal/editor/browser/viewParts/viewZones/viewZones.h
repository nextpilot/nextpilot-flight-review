// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/viewZones/viewZones.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_viewZones_viewZones {

struct IMyViewZone;
struct IComputedViewZoneProps;
class ViewZones;

// 对位 viewParts/viewZones/viewZones.ts :17 interface IMyViewZone
struct IMyViewZone
{
    QString whitespaceId;
    std::any delegate;
    bool isInHiddenArea;
    bool isVisible;
    std::any domNode;
    std::any marginDomNode;
};

// 对位 viewParts/viewZones/viewZones.ts :26 interface IComputedViewZoneProps
struct IComputedViewZoneProps
{
    bool isInHiddenArea;
    double afterViewLineNumber;
    double heightInPx;
    double minWidthInPx;
};

// 对位 viewParts/viewZones/viewZones.ts :40 class ViewZones
class ViewZones
{
public:
    std::any zones;
    double lineHeight;
    double contentWidth;
    double contentLeft;
    std::any domNode;
    std::any marginDomNode;
    std::any isInHiddenArea;
    std::any afterViewLineNumber;
    std::any heightInPx;
    std::any minWidthInPx;
    std::any lineNumber;
    std::any column;
    std::function<void()> addZone;
    std::function<void()> removeZone;
    std::function<void()> layoutZone;
    std::any whitespaceId;
    std::any delegate;
    std::any isVisible;
};

} // namespace nextpilot::plotscope::editor::viewParts_viewZones_viewZones
