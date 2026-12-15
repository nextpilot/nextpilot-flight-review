#pragma once

// 对位 VSCode src/vs/editor/common/core/text/textLength.ts 的 TextLength。
// C++ 承载：行数/列数（UTF-16 码元口径）为 int；字符串入参用 QString（UTF-16 码元
// 与基准 string 一致）。
//   TextLength.zero（textLength.ts:14）/ lengthDiffNonNegative（:16）/
//   betweenPositions（:27）/ fromPosition（:35）/ ofRange（:39）/ ofText（:43）/
//   ofSubstr（:57）/ sum（:61）/ constructor（:65）/ isZero（:70）/
//   isLessThan（:74）/ isGreaterThan（:81）/ isGreaterThanOrEqualTo（:88）/
//   equals（:95）/ compare（:99）/ add（:106）/ createRange（:114）/
//   toRange（:122）/ toLineRange（:126）/ addToPosition（:130）/
//   addToRange（:138）/ toString（:145）

#include <QString>

#include <algorithm>

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/ranges/lineRange.h"
#include "editor/common/core/ranges/offsetRange.h"

namespace nextpilot::plotscope::editor::core {

// 对位 TextLength：以「行数 + UTF-16 列数」表达的非负文本长度。
class TextLength
{
public:
    // 对位 static zero（textLength.ts:14）。
    static constexpr TextLength zero() { return TextLength(0, 0); }

    // 对位 static lengthDiffNonNegative(start, end)（textLength.ts:16）：负差截断为零。
    static TextLength lengthDiffNonNegative(const TextLength &start, const TextLength &end)
    {
        if (end.isLessThan(start))
        {
            return zero();
        }
        if (start.lineCount == end.lineCount)
        {
            return TextLength(0, end.columnCount - start.columnCount);
        }
        return TextLength(end.lineCount - start.lineCount, end.columnCount);
    }

    // 对位 static betweenPositions(position1, position2)（textLength.ts:27）。
    static TextLength betweenPositions(const Position &position1, const Position &position2)
    {
        if (position1.lineNumber == position2.lineNumber)
        {
            return TextLength(0, position2.column - position1.column);
        }
        return TextLength(position2.lineNumber - position1.lineNumber, position2.column - 1);
    }

    // 对位 static fromPosition(pos)（textLength.ts:35）。
    static TextLength fromPosition(const Position &pos) { return TextLength(pos.lineNumber - 1, pos.column - 1); }

    // 对位 static ofRange(range)（textLength.ts:39）。
    static TextLength ofRange(const Range &range)
    {
        return betweenPositions(range.getStartPosition(), range.getEndPosition());
    }

    // 对位 static ofText(text)（textLength.ts:43）：按 UTF-16 码元计列。
    static TextLength ofText(const QString &text)
    {
        int line = 0;
        int column = 0;
        const QChar *p = text.constBegin();
        const QChar *end = text.constEnd();
        // 逐 UTF-16 码元累加：基准按码点迭代、代理对计 2（c.length），与逐码元计数一致。
        for (; p != end; ++p)
        {
            if (*p == QLatin1Char('\n'))
            {
                line++;
                column = 0;
            }
            else
            {
                column += 1;
            }
        }
        return TextLength(line, column);
    }

    // 对位 static ofSubstr(str, range)（textLength.ts:57）。
    static TextLength ofSubstr(const QString &str, const OffsetRange &range) { return ofText(range.substring(str)); }

    // 对位 static sum(fragments, getLength)（textLength.ts:61）。
    template <typename T, typename F> static TextLength sum(const std::vector<T> &fragments, F getLength)
    {
        TextLength acc = zero();
        for (const T &f : fragments)
        {
            acc = acc.add(getLength(f));
        }
        return acc;
    }

    // 对位 constructor（textLength.ts:65）。
    constexpr TextLength(int lineCount, int columnCount) : lineCount(lineCount), columnCount(columnCount) {}

    // 对位 isZero()（textLength.ts:70）。
    constexpr bool isZero() const { return lineCount == 0 && columnCount == 0; }

    // 对位 isLessThan/isGreaterThan/isGreaterThanOrEqualTo（textLength.ts:74/81/88）。
    constexpr bool isLessThan(const TextLength &other) const
    {
        if (lineCount != other.lineCount)
        {
            return lineCount < other.lineCount;
        }
        return columnCount < other.columnCount;
    }
    constexpr bool isGreaterThan(const TextLength &other) const
    {
        if (lineCount != other.lineCount)
        {
            return lineCount > other.lineCount;
        }
        return columnCount > other.columnCount;
    }
    constexpr bool isGreaterThanOrEqualTo(const TextLength &other) const
    {
        if (lineCount != other.lineCount)
        {
            return lineCount > other.lineCount;
        }
        return columnCount >= other.columnCount;
    }

    // 对位 equals(other)（textLength.ts:95）。
    constexpr bool equals(const TextLength &other) const
    {
        return lineCount == other.lineCount && columnCount == other.columnCount;
    }

    // 对位 compare(other)（textLength.ts:99）。
    constexpr int compare(const TextLength &other) const
    {
        if (lineCount != other.lineCount)
        {
            return lineCount - other.lineCount;
        }
        return columnCount - other.columnCount;
    }

    // 对位 add(other)（textLength.ts:106）：同行拼接列相加，跨行后列取 other 的列。
    constexpr TextLength add(const TextLength &other) const
    {
        if (other.lineCount == 0)
        {
            return TextLength(lineCount, columnCount + other.columnCount);
        }
        return TextLength(lineCount + other.lineCount, other.columnCount);
    }

    // 对位 createRange(startPosition)（textLength.ts:114）。
    Range createRange(const Position &startPosition) const
    {
        if (lineCount == 0)
        {
            return Range(startPosition.lineNumber, startPosition.column, startPosition.lineNumber,
                         startPosition.column + columnCount);
        }
        return Range(startPosition.lineNumber, startPosition.column, startPosition.lineNumber + lineCount,
                     columnCount + 1);
    }

    // 对位 toRange()（textLength.ts:122）。
    Range toRange() const { return Range(1, 1, lineCount + 1, columnCount + 1); }

    // 对位 toLineRange()（textLength.ts:126）。
    LineRange toLineRange() const { return LineRange::ofLength(1, lineCount + 1); }

    // 对位 addToPosition(position)（textLength.ts:130）。
    Position addToPosition(const Position &position) const
    {
        if (lineCount == 0)
        {
            return Position{position.lineNumber, position.column + columnCount};
        }
        return Position{position.lineNumber + lineCount, columnCount + 1};
    }

    // 对位 addToRange(range)（textLength.ts:138）。
    Range addToRange(const Range &range) const
    {
        return Range::fromPositions(addToPosition(range.getStartPosition()), addToPosition(range.getEndPosition()));
    }

    // 对位 toString()（textLength.ts:145）。
    QString toString() const { return QStringLiteral("%1,%2").arg(lineCount).arg(columnCount); }

    int lineCount = 0;
    int columnCount = 0;
};

} // namespace nextpilot::plotscope::editor::core
