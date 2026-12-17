#pragma once

// 对位 VSCode src/vs/editor/common/core/range.ts 的 Range / IRange。
// C++ 承载：四元均为 1 基 int；构造行为与基准构造函数一致（start > end 时自动交换）。
// 基准的 union/intersect/plusRange 等集合运算按需裁剪，只留编辑器命令与剪贴板路径
// 实际消费的部分。命名空间固定在 editor::core，与 editor::Range（documentSymbols.h
// 里对位 languages.ts IRange 的符号范围）分开，避免同名两套语义。
//   IRange.startLineNumber → Range::startLineNumber（range.ts:15）
//   Range.isEmpty()        → isEmpty()（range.ts:69）
//   Range.getStartPosition → getStartPosition()（range.ts）

#include "editor/common/core/position.h"

#include <algorithm>

namespace nextpilot::plotscope::editor::core {

// 对位 range.ts :11 IRange：区间四元数据接口。
// Range implements IRange —— 字段上提到接口，实现继承（一比一 implements 关系）。
struct IRange
{
    int startLineNumber = 1;
    int startColumn = 1;
    int endLineNumber = 1;
    int endColumn = 1;
};

// 对位 Range implements IRange：区间四元（start 含、end 含）。
class Range : public IRange
{
public:
    Range() = default;

    // 对位 new Range(startLineNumber, startColumn, endLineNumber, endColumn)（range.ts:52）：
    // start 落在 end 之后时交换两对（基准同款归一）。
    Range(int startLineNumber, int startColumn, int endLineNumber, int endColumn)
    {
        if (startLineNumber > endLineNumber || (startLineNumber == endLineNumber && startColumn > endColumn))
        {
            this->startLineNumber = endLineNumber;
            this->startColumn = endColumn;
            this->endLineNumber = startLineNumber;
            this->endColumn = startColumn;
        }
        else
        {
            this->startLineNumber = startLineNumber;
            this->startColumn = startColumn;
            this->endLineNumber = endLineNumber;
            this->endColumn = endColumn;
        }
    }

    // 对位 Range.fromPositions(start, end)。
    static Range fromPositions(const Position &start, const Position &end)
    {
        return Range(start.lineNumber, start.column, end.lineNumber, end.column);
    }

    // 对位 Range.fromPositions(start)（range.ts:39 单参重载：end 默认等于 start）。
    static Range fromPositions(const Position &start)
    {
        return Range(start.lineNumber, start.column, start.lineNumber, start.column);
    }

    // 对位 Range.isEmpty()：起止同行同列。
    bool isEmpty() const { return startLineNumber == endLineNumber && startColumn == endColumn; }

    // 对位 Range.getStartPosition()。
    Position getStartPosition() const { return Position{startLineNumber, startColumn}; }
    // 对位 Range.getEndPosition()。
    Position getEndPosition() const { return Position{endLineNumber, endColumn}; }

    // 对位 Range.containsPosition(position)（range.ts:83/90）。
    bool containsPosition(const Position &position) const
    {
        if (position.lineNumber < startLineNumber || position.lineNumber > endLineNumber)
            return false;
        if (position.lineNumber == startLineNumber && position.column < startColumn)
            return false;
        if (position.lineNumber == endLineNumber && position.column > endColumn)
            return false;
        return true;
    }

    // 对位 Range.equalsRange(other)。
    bool equalsRange(const Range &other) const
    {
        return startLineNumber == other.startLineNumber && startColumn == other.startColumn &&
               endLineNumber == other.endLineNumber && endColumn == other.endColumn;
    }

    // 对位 Range.containsRange(range)（range.ts:123）。
    bool containsRange(const Range &range) const { return Range::containsRange(*this, range); }

    // 对位 static Range.containsRange(range, otherRange)（range.ts:130）：otherRange 在 range 内（相等也算）。
    static bool containsRange(const Range &range, const Range &otherRange)
    {
        if (otherRange.startLineNumber < range.startLineNumber || otherRange.endLineNumber < range.startLineNumber)
        {
            return false;
        }
        if (otherRange.startLineNumber > range.endLineNumber || otherRange.endLineNumber > range.endLineNumber)
        {
            return false;
        }
        if (otherRange.startLineNumber == range.startLineNumber && otherRange.startColumn < range.startColumn)
        {
            return false;
        }
        if (otherRange.endLineNumber == range.endLineNumber && otherRange.endColumn > range.endColumn)
        {
            return false;
        }
        return true;
    }

    // 对位 Range.plusRange(range)（range.ts:176）。
    Range plusRange(const Range &range) const { return Range::plusRange(*this, range); }

    // 对位 static Range.plusRange(a, b)（range.ts:184）：两区间的最小外包（起点取小、终点取大）。
    static Range plusRange(const Range &a, const Range &b)
    {
        int sln;
        int scol;
        int eln;
        int ecol;

        if (b.startLineNumber < a.startLineNumber)
        {
            sln = b.startLineNumber;
            scol = b.startColumn;
        }
        else if (b.startLineNumber == a.startLineNumber)
        {
            sln = b.startLineNumber;
            scol = std::min(b.startColumn, a.startColumn);
        }
        else
        {
            sln = a.startLineNumber;
            scol = a.startColumn;
        }

        if (b.endLineNumber > a.endLineNumber)
        {
            eln = b.endLineNumber;
            ecol = b.endColumn;
        }
        else if (b.endLineNumber == a.endLineNumber)
        {
            eln = b.endLineNumber;
            ecol = std::max(b.endColumn, a.endColumn);
        }
        else
        {
            eln = a.endLineNumber;
            ecol = a.endColumn;
        }

        return Range(sln, scol, eln, ecol);
    }

    // 对位 static Range.compareRangesUsingStarts(a, b)（range.ts:464）：先起点后终点的排序比较。
    // 载体差异：TS 的 null/undefined 实参不承载（C++ 引用恒存在）。
    static int compareRangesUsingStarts(const Range &a, const Range &b)
    {
        const int aStartLineNumber = a.startLineNumber | 0;
        const int bStartLineNumber = b.startLineNumber | 0;

        if (aStartLineNumber == bStartLineNumber)
        {
            const int aStartColumn = a.startColumn | 0;
            const int bStartColumn = b.startColumn | 0;

            if (aStartColumn == bStartColumn)
            {
                const int aEndLineNumber = a.endLineNumber | 0;
                const int bEndLineNumber = b.endLineNumber | 0;

                if (aEndLineNumber == bEndLineNumber)
                {
                    const int aEndColumn = a.endColumn | 0;
                    const int bEndColumn = b.endColumn | 0;
                    return aEndColumn - bEndColumn;
                }
                return aEndLineNumber - bEndLineNumber;
            }
            return aStartColumn - bStartColumn;
        }
        return aStartLineNumber - bStartLineNumber;
    }
};

} // namespace nextpilot::plotscope::editor::core
