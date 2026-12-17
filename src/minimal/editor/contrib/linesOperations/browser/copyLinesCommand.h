// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/linesOperations/browser/copyLinesCommand.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::linesOperations_browser_copyLinesCommand {

class CopyLinesCommand;

// 对位 linesOperations/browser/copyLinesCommand.ts :11 class CopyLinesCommand
class CopyLinesCommand
{
public:
    std::any selection;
    bool isCopyingDown;
    bool noop;
    std::any selectionDirection;
    std::any selectionId;
    double startLineNumberDelta;
    double endLineNumberDelta;
};

} // namespace nextpilot::plotscope::editor::linesOperations_browser_copyLinesCommand
