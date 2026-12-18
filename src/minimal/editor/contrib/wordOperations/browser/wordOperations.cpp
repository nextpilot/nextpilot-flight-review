#include "editor/contrib/wordOperations/browser/wordOperations.h"

#include "editor/browser/editorBrowser.h"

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
    editor->executeEdits(QStringLiteral("wordOperations"),
                         {core::EditOperation::replace(range, QString::fromUtf8(text))});
    return start + static_cast<int>(text.size());
}

// 对位基准 wordNavigationType → 词端语义：WordEnd → 词尾，其余（WordStart/StartFast/
// Accessibility）→ 词首。方向/扩选由调用方给出；承载消息映射归 ICodeEditor 内核侧。
bool isWordEnd(WordNavigationType nav) { return nav == WordNavigationType::WordEnd; }
} // namespace

// ---- MoveWordCommand / WordLeftCommand / WordRightCommand ----

MoveWordCommand::MoveWordCommand(const MoveWordOptions &opts)
    : EditorCommand(ICommandOptions{opts.id, nullptr, QVariantMap(), {}}), m_inSelectionMode(opts.inSelectionMode),
      m_wordNavigationType(opts.wordNavigationType)
{
}

QVariant MoveWordCommand::runEditorCommand(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                           const QVariantMap &)
{
    // 对位基准 :46-58 outPosition 经 _moveTo 置位（inSelectionMode 保留 anchor）：
    // 词导航光标移动走 ICodeEditor.moveWord 语义契约（承载消息映射归内核侧，外面不感知）。
    _move(editor);
    return QVariant();
}

void WordLeftCommand::_move(editor::ICodeEditor *editor) const
{
    editor->moveWord(isWordEnd(m_wordNavigationType), m_inSelectionMode, true);
}

void WordRightCommand::_move(editor::ICodeEditor *editor) const
{
    editor->moveWord(isWordEnd(m_wordNavigationType), m_inSelectionMode, false);
}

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

QVariant DeleteWordCommand::runEditorCommand(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                             const QVariantMap &)
{
    _delete(editor);
    return QVariant();
}

void DeleteWordLeftCommand::_delete(editor::ICodeEditor *editor) const
{
    // 对位 WordOperations.deleteWordLeft：whitespaceHeuristics → 整词删除原语；
    // 否则按 wordNavigationType 取词首/词尾（载体差异 2）。
    if (m_whitespaceHeuristics)
    {
        editor->deleteWordLeft(); // 启发式整词删除收敛进载体助手（清零裸删除消息）
        return;
    }
    // 光标字节位经契约 getOffsetAt 取得（清零 SCI_GETCURRENTPOS）。
    const int caret = editor->getModel()->getOffsetAt(editor->getSelection().getPosition());
    int from = caret;
    // 词边界经载体助手（清零 SCI_WORDENDPOSITION / SCI_WORDSTARTPOSITION）。
    if (m_wordNavigationType == WordNavigationType::WordEnd)
    {
        from = editor->wordEndPos(caret, false);
        if (from > caret)
            from = editor->wordStartPos(caret, false);
    }
    else
    {
        from = editor->wordStartPos(caret, false);
    }
    if (from < caret)
        replaceBytes(editor, from, caret, QByteArray());
}

void DeleteWordRightCommand::_delete(editor::ICodeEditor *editor) const
{
    if (m_whitespaceHeuristics)
    {
        editor->deleteWordRight(); // 启发式整词删除收敛进载体助手（清零裸删除消息）
        return;
    }
    // 光标字节位经契约 getOffsetAt 取得（清零 SCI_GETCURRENTPOS）。
    const int caret = editor->getModel()->getOffsetAt(editor->getSelection().getPosition());
    int to = caret;
    // 词边界经载体助手（清零 SCI_WORDSTARTPOSITION / SCI_WORDENDPOSITION）。
    if (m_wordNavigationType == WordNavigationType::WordEnd)
    {
        to = editor->wordStartPos(caret, false);
        if (to < caret)
            to = editor->wordEndPos(caret, false);
    }
    else
    {
        to = editor->wordEndPos(caret, false);
    }
    if (to > caret)
        replaceBytes(editor, caret, to, QByteArray());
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

QVariant DeleteInsideWord::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                               const QVariantMap &)
{
    // 对位 :485-537：词内区间 = 左词首（忽略光标贴词首的边界分类）至右词尾。
    // 光标字节位经契约取得（清零 SCI_GETCURRENTPOS），词边界经载体助手
    // （清零 SCI_WORDSTARTPOSITION / SCI_WORDENDPOSITION），置位走契约（清零 SCI_SETSEL）。
    const int caret = editor->getModel()->getOffsetAt(editor->getSelection().getPosition());
    int s = editor->wordStartPos(caret, false);
    int e = editor->wordEndPos(caret, false);
    if (s == e)
        return QVariant(); // 基准 :510：不在词中无操作
    const int caret2 = replaceBytes(editor, s, e, QByteArray());
    editor->setPosition(editor->getModel()->getPositionAt(caret2));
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
