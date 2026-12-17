// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/selections/selections.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_selections_selections {

// 对位 viewParts/selections/selections.ts :16 const enum CornerStyle
enum class CornerStyle
{
    EXTERN = 0,
    INTERN = 1,
    FLAT = 2,
};

struct IVisibleRangeEndPointStyle;
class HorizontalRangeWithStyle;
class LineVisibleRangesWithStyle;
class SelectionsOverlay;

// 对位 viewParts/selections/selections.ts :22 interface IVisibleRangeEndPointStyle
struct IVisibleRangeEndPointStyle
{
    std::any top;
    std::any bottom;
};

// 对位 viewParts/selections/selections.ts :27 class HorizontalRangeWithStyle
class HorizontalRangeWithStyle
{
public:
    double left;
    double width;
    std::any startStyle;
    std::any endStyle;
};

// 对位 viewParts/selections/selections.ts :41 class LineVisibleRangesWithStyle
class LineVisibleRangesWithStyle
{
public:
    double lineNumber;
    std::vector<std::any> ranges;
};

// 对位 viewParts/selections/selections.ts :62 class SelectionsOverlay
class SelectionsOverlay
{
public:
    std::any context;
    bool roundedSelection;
    double typicalHalfwidthCharacterWidth;
    std::vector<std::any> selections;
    std::any renderResult;
    std::any top;
    std::any bottom;
    std::vector<std::any> previousFrameVisibleRangesWithStyle;
};

} // namespace nextpilot::plotscope::editor::viewParts_selections_selections
