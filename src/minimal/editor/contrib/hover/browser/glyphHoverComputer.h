// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/glyphHoverComputer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_glyphHoverComputer {

struct IHoverMessage;
struct GlyphHoverComputerOptions;
class GlyphHoverComputer;

// 对位 hover/browser/glyphHoverComputer.ts :12 type LaneOrLineNumber
using LaneOrLineNumber = std::any;

// 对位 hover/browser/glyphHoverComputer.ts :14 interface IHoverMessage
struct IHoverMessage
{
    std::any value;
};

// 对位 hover/browser/glyphHoverComputer.ts :18 interface GlyphHoverComputerOptions
struct GlyphHoverComputerOptions
{
    double lineNumber;
    std::any laneOrLine;
};

// 对位 hover/browser/glyphHoverComputer.ts :23 class GlyphHoverComputer
class GlyphHoverComputer
{
public:
    std::any editor;
    std::any value;
};

} // namespace nextpilot::plotscope::editor::hover_browser_glyphHoverComputer
