// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/view/viewLayer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::view_viewLayer {

struct IVisibleLine;
struct ILine;
struct ILineFactory;
template <typename T> class RenderedLinesCollection;
template <typename T> class VisibleLinesCollection;
struct IRendererContext;
template <typename T> class ViewLayerRenderer;

// 对位 view/viewLayer.ts :18 interface IVisibleLine
struct IVisibleLine
{
};

// 对位 view/viewLayer.ts :34 interface ILine
struct ILine
{
};

// 对位 view/viewLayer.ts :39 interface ILineFactory
struct ILineFactory
{
};

// 对位 view/viewLayer.ts :43 class RenderedLinesCollection
template <typename T> class RenderedLinesCollection
{
public:
    std::any lineFactory;
    std::any rendLineNumberStart;
    std::any lines;
    std::any domNode;
    std::any linesCollection;
    std::any viewContext;
    std::any linesLength;
    std::any viewportData;
};

// 对位 view/viewLayer.ts :253 class VisibleLinesCollection
template <typename T> class VisibleLinesCollection
{
public:
    std::any domNode;
    std::any linesCollection;
    std::any viewContext;
    std::any lineFactory;
    std::any rendLineNumberStart;
    std::any lines;
    std::any linesLength;
    std::any viewportData;
};

// 对位 view/viewLayer.ts :376 interface IRendererContext
struct IRendererContext
{
    double rendLineNumberStart;
    std::vector<std::any> lines;
    double linesLength;
};

// 对位 view/viewLayer.ts :382 class ViewLayerRenderer
template <typename T> class ViewLayerRenderer
{
public:
    std::any domNode;
    std::any lineFactory;
    std::any viewportData;
    std::any viewContext;
    std::any rendLineNumberStart;
    std::any lines;
    std::any linesLength;
};

} // namespace nextpilot::plotscope::editor::view_viewLayer
