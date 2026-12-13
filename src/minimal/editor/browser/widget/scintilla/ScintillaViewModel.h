#pragma once

// 对位 VSCode src/vs/editor/common/viewModel.ts 的 ViewModel（编辑区命令所需子集）：
// 基准 ViewModel 承载折行、坐标转换、光标集合与装饰；本仓的折行与光标都由 Scintilla
// 内核持有，本类只做「命令读写光标状态」的契约转发，不另存一份光标真值。
//   IViewModel.model               → model()（viewModel.ts:29）
//   IViewModel.getPrimaryCursorState → getPrimaryCursorState()（:96）
//   IViewModel.getCursorStates     → getCursorStates()（:98）
//   IViewModel.setCursorStates     → setCursorStates()（:99）

#include "editor/common/cursorCommon.h"
#include "editor/common/cursorEvents.h"
#include "editor/common/viewModel.h"

#include <vector>

namespace nextpilot::plotscope::scintillaeditor {

class ScintillaEditorWidget;
class ScintillaTextModel;

// 对位 ViewModel：Scintilla 视图的视图模型（光标状态转发层）。
class ScintillaViewModel final : public editor::IViewModel
{
public:
    ScintillaViewModel(ScintillaEditorWidget *view, ScintillaTextModel *model);

    editor::ITextModel &model() override;
    editor::CursorState getPrimaryCursorState() const override;
    std::vector<editor::CursorState> getCursorStates() const override;
    bool setCursorStates(const QString &source, editor::CursorChangeReason reason,
                         const std::vector<editor::PartialCursorState> &states) override;

private:
    ScintillaEditorWidget *m_view = nullptr;
    ScintillaTextModel *m_model = nullptr;
};

} // namespace nextpilot::plotscope::scintillaeditor
