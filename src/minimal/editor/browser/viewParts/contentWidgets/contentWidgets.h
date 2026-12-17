// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/contentWidgets/contentWidgets.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_contentWidgets_contentWidgets {

class ViewContentWidgets;
struct IBoxLayoutResult;
struct IOffViewportRenderData;
struct IInViewportRenderData;
class Widget;
class PositionPair;
class Coordinate;
class AnchorCoordinate;

// 对位 viewParts/contentWidgets/contentWidgets.ts :25 class ViewContentWidgets
class ViewContentWidgets
{
public:
    std::any viewDomNode;
    std::any widgets;
    std::any domNode;
    std::any overflowingContentWidgetsDomNode;
    bool fitsAbove;
    double aboveTop;
    bool fitsBelow;
    double belowTop;
    double left;
    std::any kind;
    bool preserveFocus;
    std::any coordinate;
    std::any position;
    std::any context;
    std::any actual;
    QString id;
    bool allowEditorOverflow;
    bool suppressMouseDown;
    bool fixedOverflowWidgets;
    double contentWidth;
    double contentLeft;
    std::any primaryAnchor;
    std::any secondaryAnchor;
    std::any affinity;
    std::any preference;
    double cachedDomNodeOffsetWidth;
    double cachedDomNodeOffsetHeight;
    double maxWidth;
    bool isVisible;
    std::any renderData;
    bool useDisplayNone;
    std::any modelPosition;
    std::any viewPosition;
    std::any coordinateBrand;
    std::any top;
    std::any anchorCoordinateBrand;
    double height;
};

// 对位 viewParts/contentWidgets/contentWidgets.ts :175 interface IBoxLayoutResult
struct IBoxLayoutResult
{
    bool fitsAbove;
    double aboveTop;
    bool fitsBelow;
    double belowTop;
    double left;
};

// 对位 viewParts/contentWidgets/contentWidgets.ts :185 interface IOffViewportRenderData
struct IOffViewportRenderData
{
    std::any kind;
    bool preserveFocus;
};

// 对位 viewParts/contentWidgets/contentWidgets.ts :190 interface IInViewportRenderData
struct IInViewportRenderData
{
    std::any kind;
    std::any coordinate;
    std::any position;
};

// 对位 viewParts/contentWidgets/contentWidgets.ts :198 class Widget
class Widget
{
public:
    std::any context;
    std::any viewDomNode;
    std::any actual;
    std::any domNode;
    QString id;
    bool allowEditorOverflow;
    bool suppressMouseDown;
    bool fixedOverflowWidgets;
    double contentWidth;
    double contentLeft;
    std::any primaryAnchor;
    std::any secondaryAnchor;
    std::any affinity;
    std::any preference;
    double cachedDomNodeOffsetWidth;
    double cachedDomNodeOffsetHeight;
    double maxWidth;
    bool isVisible;
    std::any renderData;
    bool useDisplayNone;
    std::any aboveTop;
    std::any belowTop;
    std::any left;
    std::any kind;
    std::any preserveFocus;
    std::any coordinate;
    std::any position;
    std::any modelPosition;
    std::any viewPosition;
    std::any coordinateBrand;
    std::any top;
    std::any anchorCoordinateBrand;
    double height;
};

// 对位 viewParts/contentWidgets/contentWidgets.ts :607 class PositionPair
class PositionPair
{
public:
    std::any modelPosition;
    std::any viewPosition;
};

// 对位 viewParts/contentWidgets/contentWidgets.ts :614 class Coordinate
class Coordinate
{
public:
    std::any coordinateBrand;
    std::any top;
    double left;
};

// 对位 viewParts/contentWidgets/contentWidgets.ts :623 class AnchorCoordinate
class AnchorCoordinate
{
public:
    std::any anchorCoordinateBrand;
    std::any top;
    std::any left;
    double height;
};

} // namespace nextpilot::plotscope::editor::viewParts_contentWidgets_contentWidgets
