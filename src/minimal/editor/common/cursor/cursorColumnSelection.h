// 本文件对位 VSCode 1.148.0 src/vs/editor/common/cursor/cursorColumnSelection.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::cursorColumnSelection {

class ColumnSelection;
struct IColumnSelectResult;

// 对位 cursorColumnSelection.ts :10 class ColumnSelection
class ColumnSelection
{
public:
    std::any viewStates;
    std::any reversed;
    std::any fromLineNumber;
    std::any fromVisualColumn;
    std::any toLineNumber;
    std::any toVisualColumn;
};

// 对位 cursorColumnSelection.ts :119 interface IColumnSelectResult
struct IColumnSelectResult
{
    std::vector<std::any> viewStates;
    bool reversed;
    double fromLineNumber;
    double fromVisualColumn;
    double toLineNumber;
    double toVisualColumn;
};

} // namespace nextpilot::plotscope::editor::cursorColumnSelection
