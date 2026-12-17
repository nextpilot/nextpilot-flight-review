#include "editor/contrib/wordPartOperations/browser/wordPartOperations.h"

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "platform/commands/common/commands.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;
} // namespace

// ---- DeleteWordPartLeft / DeleteWordPartRight ----

DeleteWordPartLeft::DeleteWordPartLeft()
    : DeleteWordCommand(DeleteWordOptions{QStringLiteral("deleteWordPartLeft"), true, WordNavigationType::WordStart})
{
}

void DeleteWordPartLeft::_delete(ScintillaEditorWidget *editor) const
{
    // 对位 :34-40 WordPartOperations.deleteWordPartLeft：Scintilla 词原语下"移动-读取-
    // 回设"两步承载（删无可删时落文首，基准 :39 Range(1,1,1,1) 在无操作下等价）。
    const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    editor->send(SCI_WORDPARTLEFT);
    const int from = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    if (from >= caret)
        return;
    scintillaEdit::replaceRange(editor, from, caret, QByteArray());
    editor->send(SCI_SETSEL, from, from);
}

DeleteWordPartRight::DeleteWordPartRight()
    : DeleteWordCommand(DeleteWordOptions{QStringLiteral("deleteWordPartRight"), true, WordNavigationType::WordEnd})
{
}

void DeleteWordPartRight::_delete(ScintillaEditorWidget *editor) const
{
    const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    editor->send(SCI_WORDPARTRIGHT);
    const int to = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    if (to <= caret)
        return;
    scintillaEdit::replaceRange(editor, caret, to, QByteArray());
    editor->send(SCI_SETSEL, caret, caret);
}

// ---- WordPartLeftCommand / WordPartRightCommand ----

int WordPartLeftCommand::_move() const { return m_inSelectionMode ? SCI_WORDPARTLEFTEXTEND : SCI_WORDPARTLEFT; }

int WordPartRightCommand::_move() const { return m_inSelectionMode ? SCI_WORDPARTRIGHTEXTEND : SCI_WORDPARTRIGHT; }

// ---- CursorWordPart* 命令（构造参数对位基准 super({...})）----

CursorWordPartLeft::CursorWordPartLeft()
    : WordPartLeftCommand(MoveWordOptions{QStringLiteral("cursorWordPartLeft"), false, WordNavigationType::WordStart})
{
}
CursorWordPartLeftSelect::CursorWordPartLeftSelect()
    : WordPartLeftCommand(
          MoveWordOptions{QStringLiteral("cursorWordPartLeftSelect"), true, WordNavigationType::WordStart})
{
}
CursorWordPartRight::CursorWordPartRight()
    : WordPartRightCommand(MoveWordOptions{QStringLiteral("cursorWordPartRight"), false, WordNavigationType::WordEnd})
{
}
CursorWordPartRightSelect::CursorWordPartRightSelect()
    : WordPartRightCommand(
          MoveWordOptions{QStringLiteral("cursorWordPartRightSelect"), true, WordNavigationType::WordEnd})
{
}

// ---- 注册器（对位 wordPartOperations.ts:123-145）----

namespace {
struct WordPartOperationsRegistrar
{
    WordPartOperationsRegistrar()
    {
        static CursorWordPartLeft cursorWordPartLeft;
        static CursorWordPartLeftSelect cursorWordPartLeftSelect;
        static CursorWordPartRight cursorWordPartRight;
        static CursorWordPartRightSelect cursorWordPartRightSelect;
        static DeleteWordPartLeft deleteWordPartLeft;
        static DeleteWordPartRight deleteWordPartRight;
        registerEditorCommand(&cursorWordPartLeft);
        registerEditorCommand(&cursorWordPartLeftSelect);
        registerEditorCommand(&cursorWordPartRight);
        registerEditorCommand(&cursorWordPartRightSelect);
        registerEditorCommand(&deleteWordPartLeft);
        registerEditorCommand(&deleteWordPartRight);

        // 对位 :92/:111 registerCommandAlias（载体差异 3）：
        // cursorWordPartStartLeft → cursorWordPartLeft，StartLeftSelect → LeftSelect。
        auto &commands = commands::commandsRegistry();
        commands.registerCommandAlias(QStringLiteral("cursorWordPartStartLeft"), QStringLiteral("cursorWordPartLeft"));
        commands.registerCommandAlias(QStringLiteral("cursorWordPartStartLeftSelect"),
                                      QStringLiteral("cursorWordPartLeftSelect"));
    }
};

const WordPartOperationsRegistrar s_wordPartOperationsRegistrar; // NOLINT(bugprone-throwing-static-initialization)
} // namespace

} // namespace nextpilot::plotscope::editor
