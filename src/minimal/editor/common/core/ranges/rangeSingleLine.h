#pragma once

// 对位 VSCode src/vs/editor/common/core/ranges/rangeSingleLine.ts 的 RangeSingleLine。
// C++ 承载：单行列区间；fromRange 跨行返回 std::nullopt（基准 undefined，
// rangeSingleLine.ts:15）。
//   RangeSingleLine.fromRange（rangeSingleLine.ts:15）/ constructor（rangeSingleLine.ts:21）/
//   toRange（rangeSingleLine.ts:26）

#include <optional>

#include "editor/common/core/range.h"
#include "editor/common/core/ranges/columnRange.h"

namespace nextpilot::plotscope::editor::core {

// 对位 RangeSingleLine：单行内的列区间。
class RangeSingleLine
{
public:
    // 对位 static fromRange(range)（rangeSingleLine.ts:15）：跨行返回 nullopt。
    static std::optional<RangeSingleLine> fromRange(const Range &range)
    {
        if (range.endLineNumber != range.startLineNumber)
        {
            return std::nullopt;
        }
        return RangeSingleLine(range.startLineNumber, ColumnRange(range.startColumn, range.endColumn));
    }

    // 对位 constructor（rangeSingleLine.ts:21）。
    RangeSingleLine(int lineNumber, const ColumnRange &columnRange) : lineNumber(lineNumber), columnRange(columnRange)
    {
    }

    // 对位 toRange()（rangeSingleLine.ts:26）。
    Range toRange() const
    {
        return Range(lineNumber, columnRange.startColumn, lineNumber, columnRange.endColumnExclusive);
    }

    int lineNumber = 1;
    ColumnRange columnRange;
};

} // namespace nextpilot::plotscope::editor::core
