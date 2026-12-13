#pragma once

// 对位 VSCode src/vs/editor/common/cursor/cursorMoveCommands.ts 的 CursorMoveCommands
// （本仓只落命令路径实际消费的 selectAll）。
//   CursorMoveCommands.selectAll(viewModel, cursor) → selectAll()（cursorMoveCommands.ts:167）

#include "editor/common/cursorCommon.h"
#include "editor/common/viewModel.h"

namespace nextpilot::plotscope::editor::cursor {

// 对位 CursorMoveCommands（光标移动命令集合）。本仓按需裁剪：只有 selectAll。
class CursorMoveCommands
{
public:
    // 对位 selectAll(viewModel, cursor): PartialCursorState（cursorMoveCommands.ts:167）：
    // 选区取 (1,1) → (lineCount, getLineMaxColumn(lineCount))，方向 Simple。
    static PartialCursorState selectAll(IViewModel &viewModel, const CursorState &cursor)
    {
        (void)cursor; // 基准该命令不读入参 cursor，只按模型行数重算。
        ITextModel &model = viewModel.model();
        const int lineCount = model.getLineCount();
        const int maxColumn = model.getLineMaxColumn(lineCount);
        return CursorState::fromModelState(SingleCursorState(core::Range(1, 1, 1, 1), SelectionStartKind::Simple, 0,
                                                             core::Position{lineCount, maxColumn}, 0));
    }
};

} // namespace nextpilot::plotscope::editor::cursor
