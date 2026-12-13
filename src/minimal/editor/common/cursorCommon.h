#pragma once

// 对位 VSCode src/vs/editor/common/cursorCommon.ts 的 SelectionStartKind /
// SingleCursorState / CursorState / PartialCursorState / PartialModelCursorState /
// PartialViewCursorState。
// C++ 承载：PartialModelCursorState / PartialViewCursorState 的对偶「一个为空」用
// std::optional 表达（基准为 null 字段），PartialCursorState 即两者之并。
//   SelectionStartKind.Simple/Word/Line → SelectionStartKind::Simple/Word/Line（cursorCommon.ts:333）
//   SingleCursorState(selectionStart, selectionStartKind, selectionStartLeftoverVisibleColumns, position, leftoverVisibleColumns)（:347）
//   CursorState.fromModelState(modelState)（:274）
//   CursorState.fromViewState(viewState)（:278）

#include "editor/common/core/position.h"
#include "editor/common/core/range.h"
#include "editor/common/core/selection.h"

#include <optional>

namespace nextpilot::plotscope::editor {

// 对位 SelectionStartKind（cursorCommon.ts:333）：选区起点是怎么起出来的。
enum class SelectionStartKind
{
    Simple,
    Word,
    Line
};

// 对位 SingleCursorState（cursorCommon.ts:342）：单个光标在 model 或 view 上的状态。
class SingleCursorState
{
public:
    SingleCursorState() = default;
    // 对位 new SingleCursorState(selectionStart, selectionStartKind, ..., position, leftoverVisibleColumns)。
    SingleCursorState(const core::Range &selectionStart, SelectionStartKind selectionStartKind,
                      int selectionStartLeftoverVisibleColumns, const core::Position &position,
                      int leftoverVisibleColumns)
        : selectionStart(selectionStart), selectionStartKind(selectionStartKind),
          selectionStartLeftoverVisibleColumns(selectionStartLeftoverVisibleColumns), position(position),
          leftoverVisibleColumns(leftoverVisibleColumns), selection(computeSelection(selectionStart, position))
    {
    }

    // 对位 equals(other)。
    bool equals(const SingleCursorState &other) const
    {
        return selectionStartLeftoverVisibleColumns == other.selectionStartLeftoverVisibleColumns &&
               leftoverVisibleColumns == other.leftoverVisibleColumns &&
               selectionStartKind == other.selectionStartKind && position.equals(other.position) &&
               selectionStart.equalsRange(other.selectionStart);
    }

    // 对位 hasSelection()。
    bool hasSelection() const { return !selection.isEmpty() || !selectionStart.isEmpty(); }

    // 对位 readonly selectionStart: Range。
    core::Range selectionStart;
    // 对位 readonly selectionStartKind: SelectionStartKind。
    SelectionStartKind selectionStartKind = SelectionStartKind::Simple;
    // 对位 readonly selectionStartLeftoverVisibleColumns: number。
    int selectionStartLeftoverVisibleColumns = 0;
    // 对位 readonly position: Position。
    core::Position position;
    // 对位 readonly leftoverVisibleColumns: number。
    int leftoverVisibleColumns = 0;
    // 对位 readonly selection: Selection（构造期由 selectionStart + position 算出）。
    core::Selection selection;

private:
    // 对位 _computeSelection(selectionStart, position)（cursorCommon.ts:393）。
    static core::Selection computeSelection(const core::Range &selectionStart, const core::Position &position)
    {
        if (selectionStart.isEmpty() || !position.isBeforeOrEqual(selectionStart.getStartPosition()))
            return core::Selection::selectionFromRange(
                core::Range::fromPositions(selectionStart.getStartPosition(), position));
        return core::Selection::selectionFromRange(
            core::Range::fromPositions(selectionStart.getEndPosition(), position));
    }
};

// 对位 PartialModelCursorState（cursorCommon.ts:313）：只有 modelState，viewState 为 null。
struct PartialModelCursorState
{
    SingleCursorState modelState;
};

// 对位 PartialViewCursorState（cursorCommon.ts:323）：只有 viewState，modelState 为 null。
struct PartialViewCursorState
{
    SingleCursorState viewState;
};

// 对位 PartialCursorState（cursorCommon.ts:269）：CursorState | PartialModelCursorState | PartialViewCursorState。
struct PartialCursorState
{
    std::optional<SingleCursorState> modelState;
    std::optional<SingleCursorState> viewState;
};

// 对位 CursorState（cursorCommon.ts:271）：model 侧与 view 侧各一份状态。
class CursorState
{
public:
    // 对位 CursorState.fromModelState(modelState): PartialModelCursorState（:274）。
    static PartialCursorState fromModelState(const SingleCursorState &modelState)
    {
        PartialCursorState state;
        state.modelState = modelState;
        return state;
    }
    // 对位 CursorState.fromViewState(viewState): PartialViewCursorState（:278）。
    static PartialCursorState fromViewState(const SingleCursorState &viewState)
    {
        PartialCursorState state;
        state.viewState = viewState;
        return state;
    }
    // 对位 CursorState.fromModelSelection(modelSelection): PartialModelCursorState（:282）。
    static PartialCursorState fromModelSelection(const core::Selection &modelSelection)
    {
        return fromModelState(SingleCursorState(
            core::Range::fromPositions(modelSelection.getSelectionStart(), modelSelection.getSelectionStart()),
            SelectionStartKind::Simple, 0, modelSelection.getPosition(), 0));
    }

    // 对位 readonly modelState: SingleCursorState。
    SingleCursorState modelState;
    // 对位 readonly viewState: SingleCursorState。
    SingleCursorState viewState;
};

} // namespace nextpilot::plotscope::editor
