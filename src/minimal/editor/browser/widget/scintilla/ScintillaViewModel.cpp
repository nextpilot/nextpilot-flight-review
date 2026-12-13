// ScintillaViewModel.cpp —— 对位 VSCode src/vs/editor/common/viewModel.ts 的 ViewModel
// 光标状态转发。光标真值在 Scintilla 内核（anchor/caret），这里只做位置↔行列换算与写入，
// 不维护第二份光标状态。

#include "editor/browser/widget/scintilla/ScintillaViewModel.h"

#include "Scintilla.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/browser/widget/scintilla/ScintillaTextModel.h"

namespace nextpilot::plotscope::scintillaeditor {

ScintillaViewModel::ScintillaViewModel(ScintillaEditorWidget *view, ScintillaTextModel *model)
    : m_view(view), m_model(model)
{
}

editor::ITextModel &ScintillaViewModel::model() { return *m_model; }

editor::CursorState ScintillaViewModel::getPrimaryCursorState() const
{
    // 对位 getPrimaryCursorState：主光标 = selectionStart(anchor) + position(active)。
    const auto sel = m_view->getSelection();
    editor::CursorState state;
    state.modelState =
        editor::SingleCursorState(editor::core::Range::fromPositions(sel.getSelectionStart(), sel.getSelectionStart()),
                                  editor::SelectionStartKind::Simple, 0, sel.getPosition(), 0);
    state.viewState = state.modelState;
    return state;
}

std::vector<editor::CursorState> ScintillaViewModel::getCursorStates() const
{
    // 本仓单光标（基准多光标由 CursorCollection 管理），返回主光标一项。
    return {getPrimaryCursorState()};
}

bool ScintillaViewModel::setCursorStates(const QString &source, editor::CursorChangeReason reason,
                                         const std::vector<editor::PartialCursorState> &states)
{
    (void)source;
    (void)reason;
    if (states.empty())
        return false;
    // 只应用第一项（单光标承载）；优先 modelState，其次 viewState（基准 PartialCursorState 语义）。
    const editor::PartialCursorState &partial = states.front();
    const editor::SingleCursorState *state =
        partial.modelState.has_value() ? &partial.modelState.value()
                                       : (partial.viewState.has_value() ? &partial.viewState.value() : nullptr);
    if (state == nullptr)
        return false;
    const editor::core::Selection &next = state->selection;
    const editor::core::Selection current = m_view->getSelection();
    if (editor::core::Selection::selectionsEqual(current, next))
        return false;
    m_view->setSelection(next);
    return true;
}

} // namespace nextpilot::plotscope::scintillaeditor
