#include "editor/contrib/caretOperations/browser/caretOperations.h"

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

} // namespace

// ---- moveCaretCommand.ts 承载 ----

// 对位 MoveCaretCommand.getEditOperations（moveCaretCommand.ts:17-45）：单行非空选区，
// left 时选区前一个字符搬到选区之后，right 时选区后一个字符搬到选区之前；
// computeCursorState（:46-54）选区整体 ±1 列。边界：left 时 startColumn==1 无操作（:26），
// right 时 endColumn==行末 无操作（:28）。
static bool moveCaret(ScintillaEditorWidget *editor, bool left)
{
    const int selStart = static_cast<int>(editor->send(SCI_GETSELECTIONSTART));
    const int selEnd = static_cast<int>(editor->send(SCI_GETSELECTIONEND));
    if (selStart == selEnd) // 基准 :21 isEmpty 早退
        return false;
    const int line0 = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, selStart));
    if (line0 != static_cast<int>(editor->send(SCI_LINEFROMPOSITION, selEnd))) // 基准 :20 跨行早退
        return false;
    const int lineStart = static_cast<int>(editor->send(SCI_POSITIONFROMLINE, line0));
    const int lineEnd = static_cast<int>(editor->send(SCI_GETLINEENDPOSITION, line0));
    const QByteArray selText = scintillaEdit::rangeText(editor, selStart, selEnd);

    editor->send(SCI_BEGINUNDOACTION);
    int newSelStart = selStart;
    int newSelEnd = selEnd;
    if (left)
    {
        if (selStart == lineStart) // 基准 :26
        {
            editor->send(SCI_ENDUNDOACTION);
            return false;
        }
        const QByteArray charBefore = scintillaEdit::rangeText(editor, selStart - 1, selStart);
        // 基准 :29-33：删 [start-1,start)、在选区末插入该字符 → 合并为一次替换
        // [start-1, end) → selText + charBefore。
        editor->send(SCI_SETTARGETRANGE, selStart - 1, selEnd);
        const QByteArray merged = selText + charBefore;
        editor->send(SCI_REPLACETARGET, merged.size(), reinterpret_cast<sptr_t>(merged.constData()));
        newSelStart -= 1; // computeCursorState（:48-49）
        newSelEnd -= 1;
    }
    else
    {
        if (selEnd == lineEnd) // 基准 :28
        {
            editor->send(SCI_ENDUNDOACTION);
            return false;
        }
        const QByteArray charAfter = scintillaEdit::rangeText(editor, selEnd, selEnd + 1);
        // 基准 :34-38：删 [end,end+1)、在选区首插入该字符 → [start, end+1) → charAfter + selText。
        editor->send(SCI_SETTARGETRANGE, selStart, selEnd + 1);
        const QByteArray merged = charAfter + selText;
        editor->send(SCI_REPLACETARGET, merged.size(), reinterpret_cast<sptr_t>(merged.constData()));
        newSelStart += 1; // computeCursorState（:51-52）
        newSelEnd += 1;
    }
    editor->send(SCI_ENDUNDOACTION);
    editor->send(SCI_SETSEL, newSelStart, newSelEnd);
    return true;
}

bool moveCaretLeft(ScintillaEditorWidget *editor) { return moveCaret(editor, true); }

bool moveCaretRight(ScintillaEditorWidget *editor) { return moveCaret(editor, false); }

namespace {

// ---- transpose.ts 承载（TransposeLettersAction）----

// 对位 transpose.ts:20-78（TransposeLettersAction.run）：光标处换位前两个字符。
// 载体差异 1：字符邻位经 SCI_POSITIONBEFORE/AFTER（UTF-8 字素步进）。
class TransposeLettersAction final : public EditorAction
{
public:
    TransposeLettersAction()
        : EditorAction({QStringLiteral("editor.action.transposeLetters"), QStringLiteral("Transpose Letters")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :48-49：选区非空跳过（仅折叠光标参与换位）。
        if (editor->send(SCI_GETSELECTIONSTART) != editor->send(SCI_GETSELECTIONEND))
            return QVariant();
        const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        const int line1 = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, caret)) + 1;
        const int lastColumn = scintillaEdit::lineEndPos(editor, line1) - scintillaEdit::lineStartPos(editor, line1);
        const int column = caret - scintillaEdit::lineStartPos(editor, line1);
        // 基准 :54-57：文件首行且列 1（或列 2 且行长 2）无操作。
        if (line1 == 1 && (column == 0 || (column == 1 && lastColumn == 1)))
            return QVariant();

        // 基准 :63-65：行末时 endPosition 即光标，否则右移一位；
        // middle = 左邻(end)，begin = 左邻(middle)。
        int endPos = caret;
        if (caret != scintillaEdit::lineEndPos(editor, line1))
            endPos = static_cast<int>(editor->send(SCI_POSITIONAFTER, caret));
        const int middlePos = static_cast<int>(editor->send(SCI_POSITIONBEFORE, endPos));
        const int beginPos = static_cast<int>(editor->send(SCI_POSITIONBEFORE, middlePos));
        if (beginPos < 0 || beginPos >= middlePos || middlePos >= endPos)
            return QVariant();
        const QByteArray leftChar = scintillaEdit::rangeText(editor, beginPos, middlePos);
        const QByteArray rightChar = scintillaEdit::rangeText(editor, middlePos, endPos);
        // 基准 :71-73：ReplaceCommand([begin,end) → rightChar + leftChar)，光标落替换区末
        // （ReplaceCommand 保 endPosition 语义——换位后光标移过交换对）。
        scintillaEdit::replaceRange(editor, beginPos, endPos, rightChar + leftChar);
        editor->send(SCI_SETSEL, endPos, endPos);
        return QVariant();
    }
};

// ---- caretOperations.ts（MoveCaretAction :15 + 左右两子类 :46/:55）----

class MoveCaretLeftAction final : public EditorAction
{
public:
    MoveCaretLeftAction()
        : EditorAction(
              {QStringLiteral("editor.action.moveCarretLeftAction"), QStringLiteral("Move Selected Text Left")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        moveCaretLeft(editor); // 基准 :57 pushUndoStop/executeCommands → undo 组在函数内承载
        return QVariant();
    }
};

class MoveCaretRightAction final : public EditorAction
{
public:
    MoveCaretRightAction()
        : EditorAction(
              {QStringLiteral("editor.action.moveCarretRightAction"), QStringLiteral("Move Selected Text Right")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        moveCaretRight(editor);
        return QVariant();
    }
};

class CaretOperationsRegistrar
{
public:
    CaretOperationsRegistrar()
    {
        static TransposeLettersAction transpose;
        static MoveCaretLeftAction moveLeft;
        static MoveCaretRightAction moveRight;
        registerEditorAction(&transpose);
        registerEditorAction(&moveLeft);
        registerEditorAction(&moveRight);
    }
};

const CaretOperationsRegistrar s_caretOperationsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
