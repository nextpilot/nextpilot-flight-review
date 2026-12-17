// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/folding/browser/foldingDecorations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::folding_browser_foldingDecorations {

class FoldingDecorationProvider;

// 对位 folding/browser/foldingDecorations.ts :21 const foldingExpandedIcon
inline const std::any foldingExpandedIcon{};

// 对位 folding/browser/foldingDecorations.ts :22 const foldingCollapsedIcon
inline const std::any foldingCollapsedIcon{};

// 对位 folding/browser/foldingDecorations.ts :23 const foldingManualCollapsedIcon
inline const std::any foldingManualCollapsedIcon{};

// 对位 folding/browser/foldingDecorations.ts :24 const foldingManualExpandedIcon
inline const std::any foldingManualExpandedIcon{};

// 对位 folding/browser/foldingDecorations.ts :31 class FoldingDecorationProvider
class FoldingDecorationProvider
{
public:
    std::any description;
    std::any stickiness;
    std::any afterContentClassName;
    std::any isWholeLine;
    std::any linesDecorationsTooltip;
    std::any firstLineDecorationClassName;
    std::any className;
    std::any minimap;
    std::any showFoldingControls;
    std::any showFoldingHighlights;
};

} // namespace nextpilot::plotscope::editor::folding_browser_foldingDecorations
