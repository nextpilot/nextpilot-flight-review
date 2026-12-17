// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewLayout/viewLayout.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewLayout_viewLayout {

class EditorScrollDimensions;
class EditorScrollable;
class ViewLayout;

// 对位 viewLayout/viewLayout.ts :19 class EditorScrollDimensions
class EditorScrollDimensions
{
public:
    double width;
    double contentWidth;
    double scrollWidth;
    double height;
    double contentHeight;
    double scrollHeight;
};

// 对位 viewLayout/viewLayout.ts :73 class EditorScrollable
class EditorScrollable
{
public:
    std::any scrollable;
    std::any dimensions;
    std::any onDidScroll;
    std::any onDidContentSizeChange;
    std::any forceIntegerValues;
    std::any width;
    std::any scrollWidth;
    std::any height;
    std::any scrollHeight;
};

// 对位 viewLayout/viewLayout.ts :156 class ViewLayout
class ViewLayout
{
public:
    std::any configuration;
    std::any linesLayout;
    double maxLineWidth;
    double overlayWidgetsMinWidth;
    std::any scrollable;
    std::any onDidScroll;
    std::any onDidContentSizeChange;
    std::any scrollTop;
    std::any scrollTopWithoutViewZones;
    std::any scrollLeft;
};

} // namespace nextpilot::plotscope::editor::viewLayout_viewLayout
