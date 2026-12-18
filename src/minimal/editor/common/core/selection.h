#pragma once

// 对位 VSCode src/vs/editor/common/core/selection.ts 的 Selection（`extends Range`）。
// C++ 承载：与基准同构 —— 四元来自 Range（构造时按 Range 规则归一），另加
// anchor(selectionStart) 与 active(position)。方向判据与基准 getDirection 一致。
//   selectionStartLineNumber → selectionStartLineNumber()（selection.ts:54）
//   positionColumn           → positionColumn()（selection.ts:66）
//   Selection.getDirection   → getDirection()（selection.ts:107）
//   Selection.getPosition    → getPosition()（selection.ts:129）
//   Selection.liftSelection  → liftSelection()
//   Selection.selectionsEqual → selectionsEqual()

#include "editor/common/core/range.h"

namespace nextpilot::plotscope::editor::core {

// 对位 selection.ts :13 ISelection extends IRange：选区只读接口（anchor/active）。
// 本仓以独立接口承载 getter 契约（不继承 IRange，避免与 Range 形成菱形继承）；
// selectionStart/position 四元由实现类 Selection 提供（一比一 implements 关系）。
class ISelection
{
public:
    virtual ~ISelection() = default;
    virtual int selectionStartLineNumber() const = 0;
    virtual int selectionStartColumn() const = 0;
    virtual int positionLineNumber() const = 0;
    virtual int positionColumn() const = 0;
};

// 对位 SelectionDirection（selection.ts:35）。
enum class SelectionDirection
{
    LTR,
    RTL
};

// 对位 Selection implements ISelection：anchor（selectionStart）+ active（position）。
class Selection : public Range, public ISelection
{
public:
    Selection() = default;

    // 对位 new Selection(selectionStartLineNumber, selectionStartColumn, positionLineNumber, positionColumn)（selection.ts:68）：
    // 四元交给 Range 构造归一，方向两元原样保存。
    Selection(int selectionStartLineNumber, int selectionStartColumn, int positionLineNumber, int positionColumn)
        : Range(selectionStartLineNumber, selectionStartColumn, positionLineNumber, positionColumn),
          m_selectionStartLineNumber(selectionStartLineNumber), m_selectionStartColumn(selectionStartColumn),
          m_positionLineNumber(positionLineNumber), m_positionColumn(positionColumn)
    {
    }

    // 对位 new Selection(lineNumber, column, lineNumber, column)：折叠光标。
    static Selection collapsed(int lineNumber, int column) { return Selection(lineNumber, column, lineNumber, column); }
    // 对位 Selection.selectionFromRange(range)：方向按 LTR。
    static Selection selectionFromRange(const Range &range)
    {
        return Selection(range.startLineNumber, range.startColumn, range.endLineNumber, range.endColumn);
    }
    // 对位 Selection.liftSelection(sel): Selection。
    static Selection liftSelection(const Selection &sel) { return sel; }
    // 对位 Selection.selectionsEqual(a, b)。
    static bool selectionsEqual(const Selection &a, const Selection &b)
    {
        return a.selectionStartLineNumber() == b.selectionStartLineNumber() &&
               a.selectionStartColumn() == b.selectionStartColumn() &&
               a.positionLineNumber() == b.positionLineNumber() && a.positionColumn() == b.positionColumn();
    }

    // 对位 selectionStartLineNumber。
    int selectionStartLineNumber() const override { return m_selectionStartLineNumber; }
    // 对位 selectionStartColumn。
    int selectionStartColumn() const override { return m_selectionStartColumn; }
    // 对位 positionLineNumber。
    int positionLineNumber() const override { return m_positionLineNumber; }
    // 对位 positionColumn。
    int positionColumn() const override { return m_positionColumn; }

    // 对位 getSelectionStart(): Position（anchor）。
    Position getSelectionStart() const { return Position{selectionStartLineNumber(), selectionStartColumn()}; }
    // 对位 getSelectionEnd(): Position（Range 的 end）。
    Position getSelectionEnd() const { return getEndPosition(); }
    // 对位 getPosition(): Position（active）。
    Position getPosition() const { return Position{positionLineNumber(), positionColumn()}; }

    // 对位 getDirection()（selection.ts:107）：anchor 落在 Range.start 上即 LTR。
    SelectionDirection getDirection() const
    {
        return selectionStartLineNumber() == startLineNumber && selectionStartColumn() == startColumn
                   ? SelectionDirection::LTR
                   : SelectionDirection::RTL;
    }

private:
    int m_selectionStartLineNumber = 1;
    int m_selectionStartColumn = 1;
    int m_positionLineNumber = 1;
    int m_positionColumn = 1;
};

} // namespace nextpilot::plotscope::editor::core
