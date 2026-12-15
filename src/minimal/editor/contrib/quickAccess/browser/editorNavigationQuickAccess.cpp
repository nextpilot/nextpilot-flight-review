#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"

#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

void AbstractEditorNavigationQuickAccessProvider::goToLocation(scintillaeditor::ScintillaEditorWidget *editor,
                                                               int lineNumber, int column, bool preserveFocus)
{
    // 对位 editorNavigationQuickAccess.ts :190-206 goToLocation：reveal + selection
    // （preserveFocus = true 时焦点留在 picker——载体无 picker 焦点面，等价 reveal 即可）。
    if (!editor)
        return;
    editor->revealPosition(lineNumber, column);
    editor->send(SCI_SETCURRENTPOS, editor->positionFromLineColumn(lineNumber, column));
    Q_UNUSED(preserveFocus);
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
