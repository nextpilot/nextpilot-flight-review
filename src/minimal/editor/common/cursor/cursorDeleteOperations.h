// 本文件对位 VSCode 1.148.0 src/vs/editor/common/cursor/cursorDeleteOperations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::cursorDeleteOperations {

class DeleteOperations;

// 对位 cursorDeleteOperations.ts :18 class DeleteOperations
class DeleteOperations
{
public:
    std::any autoClosingDelete;
    std::any autoClosingBrackets;
    std::any autoClosingQuotes;
    std::any autoClosingPairsOpen;
    std::any model;
    std::any selections;
    std::vector<std::any> autoClosedCharacters;
    std::any startColumn;
    std::any endLineNumber;
    double endColumn;
    std::any shouldPushStackElementBefore;
    std::any shouldPushStackElementAfter;
};

} // namespace nextpilot::plotscope::editor::cursorDeleteOperations
