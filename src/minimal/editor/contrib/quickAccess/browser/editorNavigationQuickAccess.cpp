#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

void AbstractEditorNavigationQuickAccessProvider::goToLocation(scintillaeditor::ScintillaEditorWidget *editor,
                                                               const core::Range &range, bool preserveFocus)
{
    // 对位 editorNavigationQuickAccess.ts goToLocation：选区按 JUMP 来源写入 → 区间居中 → 回焦。
    if (!editor)
        return;
    editor->setSelection(core::Selection::selectionFromRange(range), QStringLiteral("code.jump"));
    editor->revealRangeInCenter(range, ScrollType::Smooth);
    if (!preserveFocus)
        editor->focus();
}

void AbstractEditorNavigationQuickAccessProvider::addDecorations(scintillaeditor::ScintillaEditorWidget *editor,
                                                                 int lineNumber, int column)
{
    // 载体差异 2：基准装饰 → 当前位置指示（SCI_SETCURRENTPOS 置位即呈现）。
    if (!editor)
        return;
    editor->send(SCI_SETCURRENTPOS, editor->positionFromLineColumn(lineNumber, column));
}

} // namespace nextpilot::plotscope::editor
