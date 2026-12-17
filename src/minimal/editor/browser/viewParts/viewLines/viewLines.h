// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/viewLines/viewLines.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_viewLines_viewLines {

class LastRenderedData;
class HorizontalRevealRangeRequest;
class HorizontalRevealSelectionsRequest;
class ViewLines;

// 对位 viewParts/viewLines/viewLines.ts :31 class LastRenderedData
class LastRenderedData
{
public:
    std::any currentVisibleRange;
};

// 对位 viewParts/viewLines/viewLines.ts :48 class HorizontalRevealRangeRequest
class HorizontalRevealRangeRequest
{
public:
    double minLineNumber;
    double maxLineNumber;
    std::any minimalReveal;
    std::any lineNumber;
    std::any startColumn;
    std::any endColumn;
    std::any startScrollTop;
    std::any stopScrollTop;
    std::any scrollType;
};

// 对位 viewParts/viewLines/viewLines.ts :67 class HorizontalRevealSelectionsRequest
class HorizontalRevealSelectionsRequest
{
public:
    double minLineNumber;
    double maxLineNumber;
    std::any minimalReveal;
    std::any selections;
    std::any startScrollTop;
    std::any stopScrollTop;
    std::any scrollType;
};

// 对位 viewParts/viewLines/viewLines.ts :97 class ViewLines
class ViewLines
{
public:
    std::any linesContent;
    std::any textRangeRestingSpot;
    std::any visibleLines;
    std::any domNode;
    double lineHeight;
    double typicalHalfwidthCharacterWidth;
    bool isViewportWrapping;
    double revealHorizontalRightPadding;
    double cursorSurroundingLines;
    QString cursorSurroundingLinesStyle;
    bool canUseLayerHinting;
    std::any viewLineOptions;
    double maxLineWidth;
    std::any asyncUpdateLineWidths;
    std::any asyncCheckMonospaceFontAssumptions;
    std::any horizontalRevealRequest;
    std::any lastRenderedData;
    bool stickyScrollEnabled;
    double maxNumberStickyLines;
    std::function<void()> createLine;
    std::any scrollTop;
    std::any scrollLeft;
    std::any maxHorizontalOffset;
};

} // namespace nextpilot::plotscope::editor::viewParts_viewLines_viewLines
