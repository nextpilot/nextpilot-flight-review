// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/indentationGuesser.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::indentationGuesser {

class SpacesDiffResult;
struct IGuessedIndentation;

// 对位 indentationGuesser.ts :9 class SpacesDiffResult
class SpacesDiffResult
{
public:
    std::any spacesDiff;
    std::any looksLikeAlignment;
};

// 对位 indentationGuesser.ts :94 interface IGuessedIndentation
struct IGuessedIndentation
{
    double tabSize;
    bool insertSpaces;
};

// 对位 indentationGuesser.ts :105 function guessIndentation
inline std::any guessIndentation() { return {}; }

} // namespace nextpilot::plotscope::editor::indentationGuesser
