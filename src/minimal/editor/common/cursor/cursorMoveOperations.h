// 本文件对位 VSCode 1.148.0 src/vs/editor/common/cursor/cursorMoveOperations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::cursorMoveOperations {

class CursorPosition;
class MoveOperations;

// 对位 cursorMoveOperations.ts :15 class CursorPosition
class CursorPosition
{
public:
    std::any cursorPositionBrand;
    double lineNumber;
    double column;
    double leftoverVisibleColumns;
};

// 对位 cursorMoveOperations.ts :29 class MoveOperations
class MoveOperations
{
public:
    double column;
};

} // namespace nextpilot::plotscope::editor::cursorMoveOperations
