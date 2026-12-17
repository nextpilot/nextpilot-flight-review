// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/find/browser/findDecorations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::find_browser_findDecorations {

class FindDecorations;

// 对位 find/browser/findDecorations.ts :15 class FindDecorations
class FindDecorations
{
public:
    std::any editor;
    std::vector<QString> decorations;
    std::vector<QString> overviewRulerApproximateDecorations;
    std::vector<QString> findScopeDecorationIds;
    std::any rangeHighlightDecorationId;
    std::any highlightedDecorationId;
    std::any startPosition;
    std::any range;
    std::any options;
    std::any description;
    std::any stickiness;
    std::any zIndex;
    std::any className;
    std::any inlineClassName;
    std::any showIfCollapsed;
    std::any overviewRuler;
    std::any color;
    std::any position;
    std::any minimap;
    std::any isWholeLine;
};

} // namespace nextpilot::plotscope::editor::find_browser_findDecorations
