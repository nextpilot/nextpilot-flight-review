#include "editor/contrib/caretOperations/browser/caretOperations.h"

#include "editor/browser/editorExtensions.h"
#include "editor/common/core/editOperation.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

} // namespace

// ---- moveCaretCommand.ts 承载 ----

// 严格对位 MoveCaretCommand.getEditOperations（moveCaretCommand.ts:17-45）：
// 单行非空选区，left 时选区前一个字符搬到选区之后，right 时选区后一个字符搬到选区之前。
// 两段编辑对位 builder.addEditOperation：删邻位字符 + 在选区另一端插入；合并为一次
// replace 是载体等价（Scintilla target 单区间替换，头注载体差异 2 已登记）。
// computeCursorState（:46-54）选区整体 ±1 列，经 executeEdits 第三参 endCursorState 承载。
// 全部走 ICodeEditor/ITextModel 契约，本贡献不再直连任何底层消息。
static bool moveCaret(editor::ICodeEditor *editor, bool left)
{
    auto *model = editor->getModel();
    if (!model)
        return false;
    const core::Selection sel = editor->getSelection();
    if (sel.startLineNumber != sel.endLineNumber || sel.isEmpty()) // 基准 :20-21 早退
        return false;
    const int line = sel.startLineNumber;
    const int sc = sel.startColumn;
    const int ec = sel.endColumn;
    if (left && sc == 1) // 基准 :26
        return false;
    if (!left && ec == model->getLineMaxColumn(line)) // 基准 :28
        return false;

    core::ISingleEditOperation op;
    core::Selection newSel;
    if (left)
    {
        // 基准 :29-32：rangeBefore=[sc-1,sc)，charBefore=getValueInRange(rangeBefore)，
        // 删 rangeBefore + 在 [ec,ec) 插入 charBefore。
        const core::Range before(line, sc - 1, line, sc);
        const QString charBefore = model->getValueInRange(before);
        const QString selText = model->getValueInRange(core::Range(line, sc, line, ec));
        // 载体等价：删 [sc-1,sc) + 插 [ec,ec)charBefore → replace [sc-1,ec) = selText+charBefore。
        op = core::EditOperation::replace(core::Range(line, sc - 1, line, ec), selText + charBefore);
        newSel = core::Selection(line, sc - 1, line, ec - 1); // computeCursorState :48-49
    }
    else
    {
        // 基准 :34-37：rangeAfter=[ec,ec+1)，charAfter=getValueInRange(rangeAfter)，
        // 删 rangeAfter + 在 [sc,sc) 插入 charAfter。
        const core::Range after(line, ec, line, ec + 1);
        const QString charAfter = model->getValueInRange(after);
        const QString selText = model->getValueInRange(core::Range(line, sc, line, ec));
        // 载体等价：删 [ec,ec+1) + 插 [sc,sc)charAfter → replace [sc,ec+1) = charAfter+selText。
        op = core::EditOperation::replace(core::Range(line, sc, line, ec + 1), charAfter + selText);
        newSel = core::Selection(line, sc + 1, line, ec + 1); // computeCursorState :51-52
    }

    // 对位基准 run :42-44 pushUndoStop/executeCommands/pushUndoStop：executeEdits
    // 内部自含撤销点（widget :1266），第三参 endCursorState 承载 computeCursorState。
    editor->pushUndoStop();
    editor->executeEdits(QStringLiteral("moveCaret"), {op}, QList<core::Selection>{newSel});
    editor->pushUndoStop();
    return true;
}

bool moveCaretLeft(editor::ICodeEditor *editor) { return moveCaret(editor, true); }

bool moveCaretRight(editor::ICodeEditor *editor) { return moveCaret(editor, false); }

// ---- caretOperations.ts（MoveCaretAction :13 + 左右两子类 :46/:55）----

MoveCaretAction::MoveCaretAction(bool left, const IActionOptions &opts) : EditorAction(opts), m_left(left) {}

QVariant MoveCaretAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &)
{
    if (!editor->hasModel()) // 基准 :38-40
        return QVariant();
    if (m_left)
        moveCaretLeft(editor);
    else
        moveCaretRight(editor);
    return QVariant();
}

MoveCaretLeftAction::MoveCaretLeftAction()
    : MoveCaretAction(true,
                      {QStringLiteral("editor.action.moveCarretLeftAction"), QStringLiteral("Move Selected Text Left")})
{
}

MoveCaretRightAction::MoveCaretRightAction()
    : MoveCaretAction(
          false, {QStringLiteral("editor.action.moveCarretRightAction"), QStringLiteral("Move Selected Text Right")})
{
}

namespace {

// ---- transpose.ts 承载（TransposeLettersAction）----

// 严格对位 transpose.ts:42-78（TransposeLettersAction.run）：折叠光标处换位前两个字符。
// 邻位对位基准 MoveOperations.leftPosition/rightPosition（:66/:67/:71）；载体差异 1：
// 经 ScintillaEditUtil.positionBefore/After（UTF-8 字素步进）承载，编辑走 ReplaceCommand
// 等价的 EditOperation::replace + executeEdits，光标终态经 endCursorState 承载。
class TransposeLettersAction final : public EditorAction
{
public:
    TransposeLettersAction()
        : EditorAction({QStringLiteral("editor.action.transposeLetters"), QStringLiteral("Transpose Letters")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        auto *model = editor->getModel();
        if (!model) // 基准 :42-44 hasModel
            return QVariant();
        // 对位 :48-49：选区非空跳过（仅折叠光标参与换位）。
        const core::Selection sel = editor->getSelection();
        if (!sel.isEmpty())
            return QVariant();

        const core::Position caret = sel.getPosition();
        const int line = caret.lineNumber;                    // 基准 :51 lineNumber
        const int column = caret.column;                      // 基准 :52 column
        const int lastColumn = model->getLineMaxColumn(line); // 基准 :54
        // 基准 :55-57：文件首行且列 1（或列 2 且行长 2）无操作。
        if (line == 1 && (column == 1 || (column == 2 && lastColumn == 2)))
            return QVariant();

        // 基准 :63-65：行末时 endPosition 即光标，否则右移一位（MoveOperations.rightPosition）；
        // middle = 左邻(end)，begin = 左邻(middle)（:66/:67）。字节坐标经模型 getOffsetAt/At 换算。
        const int caretOff = model->getOffsetAt(caret);
        int endOff = caretOff;
        const int lineEndOff = model->getOffsetAt(core::Position(line, lastColumn));
        if (caretOff != lineEndOff)
            endOff = editor->positionAfter(caretOff);
        const int middleOff = editor->positionBefore(endOff);
        const int beginOff = editor->positionBefore(middleOff);
        if (beginOff < 0 || beginOff >= middleOff || middleOff >= endOff)
            return QVariant();

        // 基准 :69-70：leftChar=[begin,middle)、rightChar=[middle,end)，行列区间经
        // getPositionAt 换成 Range，读文本走 ITextModel.getValueInRange。
        const core::Position beginPos = model->getPositionAt(beginOff);
        const core::Position middlePos = model->getPositionAt(middleOff);
        const core::Position endPos = model->getPositionAt(endOff);
        const QString leftChar = model->getValueInRange(core::Range::fromPositions(beginPos, middlePos));
        const QString rightChar = model->getValueInRange(core::Range::fromPositions(middlePos, endPos));
        // 基准 :72-73：ReplaceCommand([begin,end) → rightChar+leftChar)，光标落 endPosition
        // （ReplaceCommand 保 endPosition 语义——换位后光标移过交换对）。
        const auto op =
            core::EditOperation::replace(core::Range::fromPositions(beginPos, endPos), rightChar + leftChar);
        editor->pushUndoStop(); // 基准 :76
        editor->executeEdits(QStringLiteral("transposeLetters"), {op},
                             QList<core::Selection>{core::Selection::collapsed(endPos.lineNumber, endPos.column)});
        editor->pushUndoStop(); // 基准 :78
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
