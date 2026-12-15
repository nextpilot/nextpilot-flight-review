#pragma once

// 对位 VSCode src/vs/editor/common/core/ranges/columnRange.ts 的 ColumnRange。
// C++ 承载：1 基列区间 [startColumn, endColumnExclusive)；构造期非法抛
// std::invalid_argument，对位基准 BugIndicatingError（columnRange.ts:22）。
//   fromOffsetRange（columnRange.ts:16）/ constructor（columnRange.ts:20）/
//   toRange（columnRange.ts:31）/ equals（columnRange.ts:34）/
//   toZeroBasedOffsetRange（columnRange.ts:39）

#include "editor/common/core/range.h"
#include "editor/common/core/ranges/offsetRange.h"

#include <stdexcept>

namespace nextpilot::plotscope::editor::core {

// 对位 ColumnRange：1 基列区间。
class ColumnRange
{
public:
    // 对位 static fromOffsetRange(offsetRange)（columnRange.ts:16）：0 基 → 1 基。
    static ColumnRange fromOffsetRange(const OffsetRange &offsetRange)
    {
        return ColumnRange(offsetRange.start + 1, offsetRange.endExclusive + 1);
    }

    // 对位 constructor（columnRange.ts:20）。
    ColumnRange(int startColumn, int endColumnExclusive)
        : startColumn(startColumn), endColumnExclusive(endColumnExclusive)
    {
        if (startColumn > endColumnExclusive)
        {
            throw std::invalid_argument(QStringLiteral("startColumn %1 cannot be after endColumnExclusive %2")
                                            .arg(startColumn)
                                            .arg(endColumnExclusive)
                                            .toStdString());
        }
    }

    // 对位 toRange(lineNumber)（columnRange.ts:31）：落到单行。
    Range toRange(int lineNumber) const { return Range(lineNumber, startColumn, lineNumber, endColumnExclusive); }

    // 对位 equals(other)（columnRange.ts:34）。
    bool equals(const ColumnRange &other) const
    {
        return startColumn == other.startColumn && endColumnExclusive == other.endColumnExclusive;
    }

    // 对位 toZeroBasedOffsetRange()（columnRange.ts:39）。
    OffsetRange toZeroBasedOffsetRange() const { return OffsetRange(startColumn - 1, endColumnExclusive - 1); }

    int startColumn = 1;
    int endColumnExclusive = 1;
};

} // namespace nextpilot::plotscope::editor::core
