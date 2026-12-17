// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/linesOperations/browser/moveLinesCommand.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::linesOperations_browser_moveLinesCommand {

class MoveLinesCommand;

// 对位 linesOperations/browser/moveLinesCommand.ts :20 class MoveLinesCommand
class MoveLinesCommand
{
public:
    std::any selection;
    bool isMovingDown;
    std::any autoIndent;
    std::any selectionId;
    std::optional<bool> moveEndPositionDown;
    bool moveEndLineSelectionShrink;
    std::any model;
    std::function<void()> lineNumberMapper;
    std::optional<std::function<void()>> contentOverride;
    std::any tokenization;
    std::function<void()> getLineTokens;
    std::function<void()> getLanguageId;
    std::function<void()> getLanguageIdAtPosition;
    std::function<void()> getLineContent;
    std::function<void()> shiftIndent;
    std::function<void()> unshiftIndent;
};

} // namespace nextpilot::plotscope::editor::linesOperations_browser_moveLinesCommand
