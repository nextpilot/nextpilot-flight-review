// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewLayout/viewLinesViewportData.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewLayout_viewLinesViewportData {

class ViewportData;

// 对位 viewLayout/viewLinesViewportData.ts :14 class ViewportData
class ViewportData
{
public:
    std::vector<std::any> selections;
    double startLineNumber;
    double endLineNumber;
    std::vector<double> relativeVerticalOffset;
    std::any visibleRange;
    double bigNumbersDelta;
    std::vector<std::any> whitespaceViewportData;
    std::any model;
    double lineHeight;
    std::any partialData;
};

} // namespace nextpilot::plotscope::editor::viewLayout_viewLinesViewportData
