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

namespace nextpilot::plotscope::editor::core {

// 对位 Range：区间四元（start 含、end 含）。
class Range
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

    int startLineNumber = 1;
    int startColumn = 1;
    int endLineNumber = 1;
    int endColumn = 1;
};

} // namespace nextpilot::plotscope::editor::core
