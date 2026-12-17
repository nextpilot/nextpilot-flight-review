// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/viewParts/viewLines/viewLine.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewParts_viewLines_viewLine {

// 对位 viewParts/viewLines/viewLine.ts :345 const enum Constants
enum class Constants
{
    MaxMonospaceDistance = 300,
};

class ViewLine;
struct IRenderedViewLine;
class FastRenderedViewLine;
class RenderedViewLine;
class WebKitRenderedViewLine;

// 对位 viewParts/viewLines/viewLine.ts :52 class ViewLine
class ViewLine
{
public:
    std::any options;
    bool isMaybeInvalid;
    std::any renderedViewLine;
    std::any domNode;
    std::any input;
    std::any characterMapping;
    double charWidth;
    std::any keyColumnPixelOffsetCache;
    std::any cachedWidth;
    bool isWhitespaceOnly;
    std::any containsForeignElements;
    std::any pixelOffsetCache;
};

// 对位 viewParts/viewLines/viewLine.ts :335 interface IRenderedViewLine
struct IRenderedViewLine
{
    std::any domNode;
    std::any input;
};

// 对位 viewParts/viewLines/viewLine.ts :359 class FastRenderedViewLine
class FastRenderedViewLine
{
public:
    std::any domNode;
    std::any input;
    std::any characterMapping;
    double charWidth;
    std::any keyColumnPixelOffsetCache;
    std::any cachedWidth;
    bool isWhitespaceOnly;
    std::any containsForeignElements;
    std::any pixelOffsetCache;
};

// 对位 viewParts/viewLines/viewLine.ts :484 class RenderedViewLine
class RenderedViewLine
{
public:
    std::any domNode;
    std::any input;
    std::any characterMapping;
    bool isWhitespaceOnly;
    std::any containsForeignElements;
    double cachedWidth;
    std::any pixelOffsetCache;
};

// 对位 viewParts/viewLines/viewLine.ts :701 class WebKitRenderedViewLine
class WebKitRenderedViewLine
{
public:
    // 行为由对位基准承载
};

// 对位 viewParts/viewLines/viewLine.ts :743 function getColumnOfNodeOffset
inline std::any getColumnOfNodeOffset() { return {}; }

} // namespace nextpilot::plotscope::editor::viewParts_viewLines_viewLine
