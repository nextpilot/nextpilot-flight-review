#include "editor/contrib/wordPartOperations/browser/wordPartOperations.h"

#include "editor/browser/editorExtensions.h"
#include "platform/commands/common/commands.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;
// 对位 editor.executeEdits：字节区间 [start,end) 替换为 text（单撤销单元）。
// byte↔Position 换算经契约 ITextModel，contrib 只见中性 Range；返回插入点字节位，
// 与原 replaceRange 语义一致（start + 文本字节数）。
int replaceBytes(editor::ICodeEditor *editor, int start, int end, const QByteArray &text)
{
    const auto model = editor->getModel();
    const core::Position from = model->getPositionAt(start);
    const core::Position to = model->getPositionAt(end);
    const core::Range range(from.lineNumber, from.column, to.lineNumber, to.column);
    editor->executeEdits(QStringLiteral("wordPartOperations"),
                         {core::EditOperation::replace(range, QString::fromUtf8(text))});
    return start + static_cast<int>(text.size());
}

} // namespace

// ---- DeleteWordPartLeft / DeleteWordPartRight ----

DeleteWordPartLeft::DeleteWordPartLeft()
    : DeleteWordCommand(DeleteWordOptions{QStringLiteral("deleteWordPartLeft"), true, WordNavigationType::WordStart})
{
}

void DeleteWordPartLeft::_delete(editor::ICodeEditor *editor) const
{
    // 对位 :34-40 WordPartOperations.deleteWordPartLeft：Scintilla 词原语下"移动-读取-
    // 回设"两步承载（删无可删时落文首，基准 :39 Range(1,1,1,1) 在无操作下等价）。
    // 光标字节位经契约 getOffsetAt 取得（清零 SCI_GETCURRENTPOS），词部分移动-读取与
    // 回设置位分别收敛进载体助手与契约（清零 SCI_WORDPARTLEFT / SCI_SETSEL）。
    const int caret = editor->getModel()->getOffsetAt(editor->getSelection().getPosition());
    const int from = editor->moveWordPart(false, true);
    if (from >= caret)
        return;
    replaceBytes(editor, from, caret, QByteArray());
    editor->setPosition(editor->getModel()->getPositionAt(from));
}

DeleteWordPartRight::DeleteWordPartRight()
    : DeleteWordCommand(DeleteWordOptions{QStringLiteral("deleteWordPartRight"), true, WordNavigationType::WordEnd})
{
}

void DeleteWordPartRight::_delete(editor::ICodeEditor *editor) const
{
    // 光标字节位经契约取得（清零 SCI_GETCURRENTPOS），词部分移动-读取收敛进助手、回设走
    // 契约 setPosition（清零 SCI_WORDPARTRIGHT / SCI_SETSEL）。
    const int caret = editor->getModel()->getOffsetAt(editor->getSelection().getPosition());
    const int to = editor->moveWordPart(false, false);
    if (to <= caret)
        return;
    replaceBytes(editor, caret, to, QByteArray());
    editor->setPosition(editor->getModel()->getPositionAt(caret));
}

// ---- WordPartLeftCommand / WordPartRightCommand ----

// 词导航消息号映射收敛进载体助手（清零本单元 SCI_* 字面量）。
// inSelectionMode 决定 EXTEND（保留 anchor，对位基准 MoveWordCommand._moveTo）。
void WordPartLeftCommand::_move(editor::ICodeEditor *editor) const { editor->moveWordPart(m_inSelectionMode, true); }

void WordPartRightCommand::_move(editor::ICodeEditor *editor) const { editor->moveWordPart(m_inSelectionMode, false); }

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
