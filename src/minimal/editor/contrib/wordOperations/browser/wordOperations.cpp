#include "editor/contrib/wordOperations/browser/wordOperations.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位基准 wordNavigationType + inSelectionMode → Scintilla 词移动消息（载体差异 1）。
// WordEnd → WORD*END（+ EXTEND），其余（WordStart/StartFast/Accessibility）→ WORD*（+ EXTEND）。
int moveMessage(WordNavigationType nav, bool extend, bool left)
{
    if (nav == WordNavigationType::WordEnd)
    {
        if (left)
            return extend ? SCI_WORDLEFTENDEXTEND : SCI_WORDLEFTEND;
        return extend ? SCI_WORDRIGHTENDEXTEND : SCI_WORDRIGHTEND;
    }
    if (left)
        return extend ? SCI_WORDLEFTEXTEND : SCI_WORDLEFT;
    return extend ? SCI_WORDRIGHTEXTEND : SCI_WORDRIGHT;
}
} // namespace

// ---- MoveWordCommand / WordLeftCommand / WordRightCommand ----

MoveWordCommand::MoveWordCommand(const MoveWordOptions &opts)
    : EditorCommand(ICommandOptions{opts.id, nullptr, QVariantMap(), {}}), m_inSelectionMode(opts.inSelectionMode),
      m_wordNavigationType(opts.wordNavigationType)
{
}

QVariant MoveWordCommand::runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                           const QVariantMap &)
{
    editor->send(_move());
    return QVariant();
}

int WordLeftCommand::_move() const { return moveMessage(m_wordNavigationType, m_inSelectionMode, true); }

int WordRightCommand::_move() const { return moveMessage(m_wordNavigationType, m_inSelectionMode, false); }

// ---- 左向 cursor 命令（构造参数对位基准 super({...})）----
CursorWordStartLeft::CursorWordStartLeft()
    : WordLeftCommand(MoveWordOptions{QStringLiteral("cursorWordStartLeft"), false, WordNavigationType::WordStart})
{
}
CursorWordEndLeft::CursorWordEndLeft()
    : WordLeftCommand(MoveWordOptions{QStringLiteral("cursorWordEndLeft"), false, WordNavigationType::WordEnd})
{
}
CursorWordLeft::CursorWordLeft()
    : WordLeftCommand(MoveWordOptions{QStringLiteral("cursorWordLeft"), false, WordNavigationType::WordStartFast})
{
}
CursorWordStartLeftSelect::CursorWordStartLeftSelect()
    : WordLeftCommand(MoveWordOptions{QStringLiteral("cursorWordStartLeftSelect"), true, WordNavigationType::WordStart})
{
}
CursorWordEndLeftSelect::CursorWordEndLeftSelect()
    : WordLeftCommand(MoveWordOptions{QStringLiteral("cursorWordEndLeftSelect"), true, WordNavigationType::WordEnd})
{
}
CursorWordLeftSelect::CursorWordLeftSelect()
    : WordLeftCommand(MoveWordOptions{QStringLiteral("cursorWordLeftSelect"), true, WordNavigationType::WordStartFast})
{
}
CursorWordAccessibilityLeft::CursorWordAccessibilityLeft()
    : WordLeftCommand(
          MoveWordOptions{QStringLiteral("cursorWordAccessibilityLeft"), false, WordNavigationType::WordAccessibility})
{
}
CursorWordAccessibilityLeftSelect::CursorWordAccessibilityLeftSelect()
    : WordLeftCommand(MoveWordOptions{QStringLiteral("cursorWordAccessibilityLeftSelect"), true,
                                      WordNavigationType::WordAccessibility})
{
}

// ---- 右向 cursor 命令 ----
CursorWordStartRight::CursorWordStartRight()
    : WordRightCommand(MoveWordOptions{QStringLiteral("cursorWordStartRight"), false, WordNavigationType::WordStart})
{
}
CursorWordEndRight::CursorWordEndRight()
    : WordRightCommand(MoveWordOptions{QStringLiteral("cursorWordEndRight"), false, WordNavigationType::WordEnd})
{
}
CursorWordRight::CursorWordRight()
    : WordRightCommand(MoveWordOptions{QStringLiteral("cursorWordRight"), false, WordNavigationType::WordEnd})
{
}
CursorWordStartRightSelect::CursorWordStartRightSelect()
    : WordRightCommand(
          MoveWordOptions{QStringLiteral("cursorWordStartRightSelect"), true, WordNavigationType::WordStart})
{
}
CursorWordEndRightSelect::CursorWordEndRightSelect()
    : WordRightCommand(MoveWordOptions{QStringLiteral("cursorWordEndRightSelect"), true, WordNavigationType::WordEnd})
{
}
CursorWordRightSelect::CursorWordRightSelect()
    : WordRightCommand(MoveWordOptions{QStringLiteral("cursorWordRightSelect"), true, WordNavigationType::WordEnd})
{
}
CursorWordAccessibilityRight::CursorWordAccessibilityRight()
    : WordRightCommand(
          MoveWordOptions{QStringLiteral("cursorWordAccessibilityRight"), false, WordNavigationType::WordAccessibility})
{
}
CursorWordAccessibilityRightSelect::CursorWordAccessibilityRightSelect()
    : WordRightCommand(MoveWordOptions{QStringLiteral("cursorWordAccessibilityRightSelect"), true,
                                       WordNavigationType::WordAccessibility})
{
}

// ---- DeleteWordCommand / DeleteWordLeftCommand / DeleteWordRightCommand ----

DeleteWordCommand::DeleteWordCommand(const DeleteWordOptions &opts)
    : EditorCommand(ICommandOptions{opts.id, nullptr, QVariantMap(), {}}),
      m_whitespaceHeuristics(opts.whitespaceHeuristics), m_wordNavigationType(opts.wordNavigationType)
{
}

QVariant DeleteWordCommand::runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                             const QVariantMap &)
{
    _delete(editor);
    return QVariant();
}

void DeleteWordLeftCommand::_delete(ScintillaEditorWidget *editor) const
{
    // 对位 WordOperations.deleteWordLeft：whitespaceHeuristics → 整词删除原语；
    // 否则按 wordNavigationType 取词首/词尾（载体差异 2）。
    if (m_whitespaceHeuristics)
    {
        editor->send(SCI_DELWORDLEFT);
        return;
    }
    const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    int from = caret;
    if (m_wordNavigationType == WordNavigationType::WordEnd)
    {
        from = static_cast<int>(editor->send(SCI_WORDENDPOSITION, caret, false));
        if (from > caret)
            from = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, caret, false));
    }
    else
    {
        from = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, caret, false));
    }
    if (from < caret)
        scintillaEdit::replaceRange(editor, from, caret, QByteArray());
}

void DeleteWordRightCommand::_delete(ScintillaEditorWidget *editor) const
{
    if (m_whitespaceHeuristics)
    {
        editor->send(SCI_DELWORDRIGHT);
        return;
    }
    const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    int to = caret;
    if (m_wordNavigationType == WordNavigationType::WordEnd)
    {
        to = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, caret, false));
        if (to < caret)
            to = static_cast<int>(editor->send(SCI_WORDENDPOSITION, caret, false));
    }
    else
    {
        to = static_cast<int>(editor->send(SCI_WORDENDPOSITION, caret, false));
    }
    if (to > caret)
        scintillaEdit::replaceRange(editor, caret, to, QByteArray());
}

// ---- delete 命令（构造参数对位基准 super({...})）----
DeleteWordStartLeft::DeleteWordStartLeft()
    : DeleteWordLeftCommand(
          DeleteWordOptions{QStringLiteral("deleteWordStartLeft"), false, WordNavigationType::WordStart})
{
}
DeleteWordEndLeft::DeleteWordEndLeft()
    : DeleteWordLeftCommand(DeleteWordOptions{QStringLiteral("deleteWordEndLeft"), false, WordNavigationType::WordEnd})
{
}
DeleteWordLeft::DeleteWordLeft()
    : DeleteWordLeftCommand(DeleteWordOptions{QStringLiteral("deleteWordLeft"), true, WordNavigationType::WordStart})
{
}
DeleteWordStartRight::DeleteWordStartRight()
    : DeleteWordRightCommand(
          DeleteWordOptions{QStringLiteral("deleteWordStartRight"), false, WordNavigationType::WordStart})
{
}
DeleteWordEndRight::DeleteWordEndRight()
    : DeleteWordRightCommand(
          DeleteWordOptions{QStringLiteral("deleteWordEndRight"), false, WordNavigationType::WordEnd})
{
}
DeleteWordRight::DeleteWordRight()
    : DeleteWordRightCommand(DeleteWordOptions{QStringLiteral("deleteWordRight"), true, WordNavigationType::WordEnd})
{
}

// ---- DeleteInsideWord ----

DeleteInsideWord::DeleteInsideWord() : EditorAction({QStringLiteral("deleteInsideWord"), QStringLiteral("Delete Word")})
{
}

QVariant DeleteInsideWord::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                               const QVariantMap &)
{
    // 对位 :485-537：词内区间 = 左词首（忽略光标贴词首的边界分类）至右词尾。
    const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    int s = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, caret, false));
    int e = static_cast<int>(editor->send(SCI_WORDENDPOSITION, caret, false));
    if (s == e)
        return QVariant(); // 基准 :510：不在词中无操作
    const int caret2 = scintillaEdit::replaceRange(editor, s, e, QByteArray());
    editor->send(SCI_SETSEL, caret2, caret2);
    return QVariant();
}

// ---- 注册器（对位 wordOperations.ts:518-540）----
namespace {
struct WordOperationsRegistrar
{
    WordOperationsRegistrar()
    {
        static CursorWordStartLeft cursorWordStartLeft;
        static CursorWordEndLeft cursorWordEndLeft;
        static CursorWordLeft cursorWordLeft;
        static CursorWordStartLeftSelect cursorWordStartLeftSelect;
        static CursorWordEndLeftSelect cursorWordEndLeftSelect;
        static CursorWordLeftSelect cursorWordLeftSelect;
        static CursorWordAccessibilityLeft cursorWordAccessibilityLeft;
        static CursorWordAccessibilityLeftSelect cursorWordAccessibilityLeftSelect;
        static CursorWordStartRight cursorWordStartRight;
        static CursorWordEndRight cursorWordEndRight;
        static CursorWordRight cursorWordRight;
        static CursorWordStartRightSelect cursorWordStartRightSelect;
        static CursorWordEndRightSelect cursorWordEndRightSelect;
        static CursorWordRightSelect cursorWordRightSelect;
        static CursorWordAccessibilityRight cursorWordAccessibilityRight;
        static CursorWordAccessibilityRightSelect cursorWordAccessibilityRightSelect;

        static DeleteWordStartLeft deleteWordStartLeft;
        static DeleteWordEndLeft deleteWordEndLeft;
        static DeleteWordLeft deleteWordLeft;
        static DeleteWordStartRight deleteWordStartRight;
        static DeleteWordEndRight deleteWordEndRight;
        static DeleteWordRight deleteWordRight;
        static DeleteInsideWord deleteInsideWord;

        registerEditorCommand(&cursorWordStartLeft);
        registerEditorCommand(&cursorWordEndLeft);
        registerEditorCommand(&cursorWordLeft);
        registerEditorCommand(&cursorWordStartLeftSelect);
        registerEditorCommand(&cursorWordEndLeftSelect);
        registerEditorCommand(&cursorWordLeftSelect);
        registerEditorCommand(&cursorWordAccessibilityLeft);
        registerEditorCommand(&cursorWordAccessibilityLeftSelect);
        registerEditorCommand(&cursorWordStartRight);
        registerEditorCommand(&cursorWordEndRight);
        registerEditorCommand(&cursorWordRight);
        registerEditorCommand(&cursorWordStartRightSelect);
        registerEditorCommand(&cursorWordEndRightSelect);
        registerEditorCommand(&cursorWordRightSelect);
        registerEditorCommand(&cursorWordAccessibilityRight);
        registerEditorCommand(&cursorWordAccessibilityRightSelect);
        registerEditorCommand(&deleteWordStartLeft);
        registerEditorCommand(&deleteWordEndLeft);
        registerEditorCommand(&deleteWordLeft);
        registerEditorCommand(&deleteWordStartRight);
        registerEditorCommand(&deleteWordEndRight);
        registerEditorCommand(&deleteWordRight);
        registerEditorAction(&deleteInsideWord);
    }
};

const WordOperationsRegistrar s_wordOperationsRegistrar; // NOLINT(bugprone-throwing-static-initialization)
} // namespace

} // namespace nextpilot::plotscope::editor
