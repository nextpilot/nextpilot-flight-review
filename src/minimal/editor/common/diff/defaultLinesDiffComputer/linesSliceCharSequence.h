// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/defaultLinesDiffComputer/linesSliceCharSequence.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_linesSliceCharSequence {

// 对位 defaultLinesDiffComputer/linesSliceCharSequence.ts :197 const enum CharBoundaryCategory
enum class CharBoundaryCategory
{
    WordLower = 0,
    WordUpper = 1,
    WordNumber = 2,
    End = 3,
    Other = 4,
    Separator = 5,
    Space = 6,
    LineBreakCR = 7,
    LineBreakLF = 8,
};

class LinesSliceCharSequence;

// 对位 defaultLinesDiffComputer/linesSliceCharSequence.ts :14 class LinesSliceCharSequence
class LinesSliceCharSequence
{
public:
    std::vector<std::any> elements;
    std::vector<std::any> firstElementOffsetByLineIdx;
    std::vector<std::any> lineStartOffsets;
    std::vector<std::any> trimmedWsLengthsByLineIdx;
};

} // namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_linesSliceCharSequence
