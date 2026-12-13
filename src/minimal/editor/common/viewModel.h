#pragma once

// 对位 VSCode src/vs/editor/common/viewModel.ts 的 IViewModel（编辑区命令所需子集）。
// C++ 承载：基准的 ICoordinatesConverter / 折行信息 / 装饰等大面按需裁剪，这里只保留
// 「命令拿到模型、读到/写入光标状态」这一条线，供 coreCommands 的 SelectAll 等对位。
//   IViewModel.model                  → model()（viewModel.ts:29）
//   IViewModel.getPrimaryCursorState  → getPrimaryCursorState()（:96）
//   IViewModel.getCursorStates        → getCursorStates()（:98）
//   IViewModel.setCursorStates        → setCursorStates()（:99）

#include "editor/common/cursorCommon.h"
#include "editor/common/cursorEvents.h"
#include "editor/common/model.h"

#include <vector>

namespace nextpilot::plotscope::editor {

// 对位 IViewModel：视图模型（命令侧唯一入口，区别于 ICodeEditor 的呈现面）。
class IViewModel
{
public:
    virtual ~IViewModel() = default;

    // 对位 readonly model: ITextModel。
    virtual ITextModel &model() = 0;

    // 对位 getPrimaryCursorState(): CursorState。
    virtual CursorState getPrimaryCursorState() const = 0;
    // 对位 getCursorStates(): CursorState[]。
    virtual std::vector<CursorState> getCursorStates() const = 0;
    // 对位 setCursorStates(source, reason, states): boolean。
    // 返回是否真的改了状态（基准语义：无变化返回 false）。
    virtual bool setCursorStates(const QString &source, CursorChangeReason reason,
                                 const std::vector<PartialCursorState> &states) = 0;
};

} // namespace nextpilot::plotscope::editor
