// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/stableEditorScroll.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::stableEditorScroll {

class StableEditorScrollState;
class StableEditorBottomScrollState;

// 对位 stableEditorScroll.ts :10 class StableEditorScrollState
class StableEditorScrollState
{
public:
    std::any initialScrollTop;
    std::any initialContentHeight;
    std::any visiblePosition;
    std::any visiblePositionScrollDelta;
    std::any cursorPosition;
};

// 对位 stableEditorScroll.ts :68 class StableEditorBottomScrollState
class StableEditorBottomScrollState
{
public:
    std::any initialScrollTop;
    std::any initialContentHeight;
    std::any visiblePosition;
    std::any visiblePositionScrollDelta;
};

} // namespace nextpilot::plotscope::editor::stableEditorScroll
