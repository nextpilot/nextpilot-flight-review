#include "editor/contrib/linesOperations/browser/linesOperations.h"

#include "editor/browser/editorBrowser.h"

#include <QApplication>
#include <QCollator>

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
    editor->executeEdits(QStringLiteral("linesOperations"),
                         {core::EditOperation::replace(range, QString::fromUtf8(text))});
    return start + static_cast<int>(text.size());
}

// 对位 model.getLineContent(line)：1 基行闭区间的行文本集合（不含 EOL）。
// 承载层 lineTexts 收敛到 ITextModel 中性 API，行号口径不变。
QList<QByteArray> lineTextsOf(editor::ICodeEditor *editor, int startLine1, int endLine1)
{
    QList<QByteArray> out;
    for (int line = startLine1; line <= endLine1; ++line)
        out.append(editor->getModel()->getLineContent(line).toUtf8());
    return out;
}

// 对位 editor.executeEdits：行闭区间整块替换（含行间 EOL），单撤销单元。
// 范围 [行首(startLine1), 行末(endLine1)] 以 1 基行列 Range 表达（对位 VSCode 的
// executeEdits，字节偏移换算由承载层 ITextModel 完成，contrib 只见中性 Range）。
void replaceLinesViaEdits(editor::ICodeEditor *editor, int startLine1, int endLine1, const QList<QByteArray> &newLines)
{
    const QString eol = editor->getModel()->getEOL();
    QString joined;
    for (int i = 0; i < newLines.size(); ++i)
    {
        if (i > 0)
            joined += eol;
        joined += QString::fromUtf8(newLines.at(i));
    }
    const core::Range range(startLine1, 1, endLine1, editor->getModel()->getLineMaxColumn(endLine1));
    editor->executeEdits(QStringLiteral("linesOperations"), {core::EditOperation::replace(range, joined)});
}

// 对位 selection 起始行：把 [s,e) 位置区间映射到 1 基行区间。
// 对位基准 comment.ts:41 / linesOperations 各处 getSelections() 行号：字节位经契约
// ITextModel.getPositionAt 换成 1 基行（清零 SCI_LINEFROMPOSITION×2）。
void selectionLinesRange(editor::ICodeEditor *editor, int &startLine1, int &endLine1)
{
    const int s = editor->getModel()->getOffsetAt(editor->getSelection().getStartPosition());
    const int e = editor->getModel()->getOffsetAt(editor->getSelection().getEndPosition());
    startLine1 = editor->getModel()->getPositionAt(s).lineNumber;
    endLine1 = editor->getModel()->getPositionAt(e).lineNumber;
}

// 对位 TypeOperations.indent：选区每行行首插入一个缩进单位（insertSpaces ? tabSize 空格 : tab）。
void indentLines(editor::ICodeEditor *editor, int startLine1, int endLine1)
{
    const QString unit = editor->insertSpaces() ? QString(editor->tabSize(), QLatin1Char(' ')) : QStringLiteral("\t");
    QList<core::ISingleEditOperation> ops;
    for (int line = startLine1; line <= endLine1; ++line)
        ops.append(core::EditOperation::insert(core::Position(line, 1), unit));
    editor->executeEdits(QStringLiteral("linesOperations"), ops);
}

// 对位 TypeOperations.outdent：选区每行行首删至多一个缩进单位（tab 删 1，空格删至多 tabSize）。
void outdentLines(editor::ICodeEditor *editor, int startLine1, int endLine1)
{
    QList<core::ISingleEditOperation> ops;
    for (int line = startLine1; line <= endLine1; ++line)
    {
        const QString text = editor->getModel()->getLineContent(line);
        int remove = 0;
        if (!text.isEmpty() && text.at(0) == QLatin1Char('\t'))
        {
            remove = 1;
        }
        else
        {
            while (remove < text.size() && remove < editor->tabSize() && text.at(remove) == QLatin1Char(' '))
                ++remove;
        }
        if (remove > 0)
            ops.append(core::EditOperation::delete_(core::Range(line, 1, line, remove + 1)));
    }
    editor->executeEdits(QStringLiteral("linesOperations"), ops);
}

void setSelectionByLine(editor::ICodeEditor *editor, int line1)
{
    // 对位基准 setPosition(line,1)：字节位换算经契约承载（清零 SCI_SETSEL /
    // SCI_POSITIONFROMLINE）。setPosition 内含 reveal，折叠选区到该行首。
    editor->setPosition(core::Position(line1, 1));
}

// ---- 大小写转换纯函数（对位 AbstractCaseAction 各派生 _modifyText 算法）----

QByteArray upperCase(const QByteArray &text) { return QString::fromUtf8(text).toUpper().toUtf8(); }

QByteArray lowerCase(const QByteArray &text) { return QString::fromUtf8(text).toLower().toUtf8(); }

QByteArray titleCase(const QByteArray &text)
{
    QString s = QString::fromUtf8(text);
    bool wordStart = true;
    for (QChar &ch : s)
    {
        if (ch.isLetterOrNumber())
        {
            ch = wordStart ? ch.toUpper() : ch.toLower();
            wordStart = false;
        }
        else
            wordStart = true;
    }
    return s.toUtf8();
}

QByteArray snakeCase(const QByteArray &text)
{
    QString s = QString::fromUtf8(text);
    QString out;
    for (int i = 0; i < s.size(); ++i)
    {
        const QChar ch = s.at(i);
        const bool lower2Upper =
            i > 0 && ch.isUpper() && (s.at(i - 1).isLower() || (i + 1 < s.size() && s.at(i + 1).isLower()));
        if (lower2Upper && ch.isLetterOrNumber())
            out += QLatin1Char('_');
        out += ch.toLower();
    }
    return out.toUtf8();
}

QByteArray camelCase(const QByteArray &text, bool pascal)
{
    QString s = QString::fromUtf8(text);
    QString out;
    bool wordStart = true;
    for (const QChar &ch : s)
    {
        if (ch.isLetterOrNumber())
        {
            out += wordStart ? (pascal ? ch.toUpper() : ch.toLower()) : ch;
            wordStart = false;
        }
        else
            wordStart = true;
    }
    return out.toUtf8();
}

// KebabCaseAction._modifyText（:1362-1370）：camel 边界连字符化 + 全小写 + '_' → '-'。
QByteArray kebabCase(const QByteArray &text)
{
    QString s = snakeCase(text);
    s.replace(QLatin1Char('_'), QLatin1Char('-'));
    return s.toUtf8();
}

} // namespace

QCollator sortLinesCollator()
{
    // 对位 sortLinesCommand.ts:14 `new Collator()`：区域感知比较器。
    return QCollator();
}

// ---- AbstractCopyLinesAction / CopyLinesUpAction / CopyLinesDownAction ----

AbstractCopyLinesAction::AbstractCopyLinesAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant AbstractCopyLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                      const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    const QList<QByteArray> texts = lineTextsOf(editor, startLine1, endLine1);
    QList<QByteArray> duplicated = texts + texts;
    replaceLinesViaEdits(editor, startLine1, endLine1, duplicated);
    setSelectionByLine(editor, m_down ? startLine1 + texts.size() : startLine1);
    return QVariant();
}

CopyLinesUpAction::CopyLinesUpAction()
    : AbstractCopyLinesAction({QStringLiteral("editor.action.copyLinesUpAction"), QStringLiteral("Copy Line Up")})
{
    m_down = false;
}

CopyLinesDownAction::CopyLinesDownAction()
    : AbstractCopyLinesAction({QStringLiteral("editor.action.copyLinesDownAction"), QStringLiteral("Copy Line Down")})
{
    m_down = true;
}

// ---- DuplicateSelectionAction ----

DuplicateSelectionAction::DuplicateSelectionAction()
    : EditorAction({QStringLiteral("editor.action.duplicateSelection"), QStringLiteral("Duplicate Selection")})
{
}
QVariant DuplicateSelectionAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                       const QVariantMap &)
{
    // 对位基准 :145-148 executeCommands(CopyLinesCommand / ReplaceCommandThatSelectsText)：
    // 空选区复制当前行、非空选区复制选区涉及的行并重选，走 executeEdits（清零 SCI_SELECTIONDUPLICATE）。
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    const QList<QByteArray> texts = lineTextsOf(editor, startLine1, endLine1);
    replaceLinesViaEdits(editor, startLine1, endLine1, texts + texts);
    setSelectionByLine(editor, startLine1 + texts.size());
    return QVariant();
}

// ---- AbstractMoveLinesAction / MoveLinesUpAction / MoveLinesDownAction ----

AbstractMoveLinesAction::AbstractMoveLinesAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant AbstractMoveLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                      const QVariantMap &)
{
    // 对位基准 :176 选区起止行：字节位经契约 getPositionAt 换成 1 基行
    // （清零 SCI_LINEFROMPOSITION×2 / SCI_GETSELECTIONSTART / SCI_GETSELECTIONEND）。
    int selStart = 0;
    int selEnd = 0;
    selStart = editor->getModel()->getOffsetAt(editor->getSelection().getStartPosition());
    selEnd = editor->getModel()->getOffsetAt(editor->getSelection().getEndPosition());
    // reindentMovedLines 沿用原 0 基行号约定（原 SCI_LINEFROMPOSITION 返回 0 基），
    // 故契约 1 基行号各减 1 后再传入，语义不变。
    const int selStartLine = editor->getModel()->getPositionAt(selStart).lineNumber - 1;
    const int selEndLine = editor->getModel()->getPositionAt(selEnd).lineNumber - 1;
    // 对位基准 :184-186 pushUndoStop / executeCommands / pushUndoStop：
    // 行块与相邻行交换经 executeEdits（清零 SCI_MOVESELECTEDLINESUP/DOWN）。
    const int totalLines = editor->getModel()->getLineCount();
    const int first = selStartLine + 1; // 0 基 → 1 基
    const int last = selEndLine + 1;
    editor->pushUndoStop();
    if (m_up && first > 1)
    {
        const QList<QByteArray> block = lineTextsOf(editor, first, last);
        const QByteArray neighbor = editor->getModel()->getLineContent(first - 1).toUtf8();
        QList<QByteArray> reordered{neighbor};
        reordered.append(block);
        replaceLinesViaEdits(editor, first - 1, last, reordered);
    }
    else if (!m_up && last < totalLines)
    {
        const QList<QByteArray> block = lineTextsOf(editor, first, last);
        const QByteArray neighbor = editor->getModel()->getLineContent(last + 1).toUtf8();
        QList<QByteArray> reordered = block;
        reordered.append(neighbor);
        replaceLinesViaEdits(editor, first, last + 1, reordered);
    }
    reindentMovedLines(editor, selStartLine, selEndLine, m_up);
    editor->popUndoStop();
    return QVariant();
}

void AbstractMoveLinesAction::reindentMovedLines(editor::ICodeEditor *editor, int selStartLine, int selEndLine, bool up)
{
    const int movedFirst = up ? selStartLine - 1 : selStartLine + 1;
    const int movedLast = up ? selEndLine - 1 : selEndLine + 1;
    const int neighbor = up ? movedFirst + 1 : movedFirst - 1;
    // 对位基准 getModel().getLineCount()：契约行计数（清零 SCI_GETLINECOUNT）。
    const int totalLines = editor->getModel()->getLineCount();
    if (neighbor < 0 || neighbor > totalLines - 1)
        return;
    // 行文本经契约 getLineContent(1 基) 读取（清零 SCI_LINELENGTH×2 / SCI_GETLINE×2）。
    // 缩进只由 ASCII 空格/tab 构成，QString::toUtf8 后字节序与原文 SCI 字节缓冲等价。
    const QByteArray buf = editor->getModel()->getLineContent(neighbor + 1).toUtf8();
    int indentEnd = 0;
    for (; indentEnd < buf.size(); ++indentEnd)
        if (buf.at(indentEnd) != ' ' && buf.at(indentEnd) != '\t')
            break;
    const QByteArray neighborIndent = buf.left(indentEnd);
    for (int line = qMin(movedFirst, movedLast); line <= qMax(movedFirst, movedLast); ++line)
    {
        if (line < 0 || line > totalLines - 1)
            continue;
        // 行首字节位经契约 getOffsetAt(Position(1 基行,1)) 换算（清零 SCI_POSITIONFROMLINE）。
        const int lineStart = editor->getModel()->getOffsetAt(core::Position(line + 1, 1));
        const QByteArray lbuf = editor->getModel()->getLineContent(line + 1).toUtf8();
        int curEnd = 0;
        for (; curEnd < lbuf.size(); ++curEnd)
            if (lbuf.at(curEnd) != ' ' && lbuf.at(curEnd) != '\t')
                break;
        const QByteArray current = lbuf.left(curEnd);
        if (current != neighborIndent)
            replaceBytes(editor, lineStart, lineStart + current.size(), neighborIndent);
    }
}

MoveLinesUpAction::MoveLinesUpAction()
    : AbstractMoveLinesAction({QStringLiteral("editor.action.moveLinesUpAction"), QStringLiteral("Move Line Up")})
{
    m_up = true;
}

MoveLinesDownAction::MoveLinesDownAction()
    : AbstractMoveLinesAction({QStringLiteral("editor.action.moveLinesDownAction"), QStringLiteral("Move Line Down")})
{
    m_up = false;
}

// ---- AbstractSortLinesAction / SortLinesAscendingAction / SortLinesDescendingAction ----

AbstractSortLinesAction::AbstractSortLinesAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant AbstractSortLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                      const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    if (startLine1 == endLine1)
        return QVariant();
    QList<QByteArray> texts = lineTextsOf(editor, startLine1, endLine1);
    QCollator collator = sortLinesCollator();
    std::stable_sort(texts.begin(), texts.end(), [&collator, this](const QByteArray &a, const QByteArray &b) {
        const int cmp = collator.compare(QString::fromUtf8(a), QString::fromUtf8(b));
        return m_descending ? cmp > 0 : cmp < 0;
    });
    replaceLinesViaEdits(editor, startLine1, endLine1, texts);
    return QVariant();
}

SortLinesAscendingAction::SortLinesAscendingAction()
    : AbstractSortLinesAction(
          {QStringLiteral("editor.action.sortLinesAscending"), QStringLiteral("Sort Lines Ascending")})
{
    m_descending = false;
}

SortLinesDescendingAction::SortLinesDescendingAction()
    : AbstractSortLinesAction(
          {QStringLiteral("editor.action.sortLinesDescending"), QStringLiteral("Sort Lines Descending")})
{
    m_descending = true;
}

// ---- DeleteDuplicateLinesAction ----

DeleteDuplicateLinesAction::DeleteDuplicateLinesAction()
    : EditorAction({QStringLiteral("editor.action.removeDuplicateLines"), QStringLiteral("Delete Duplicate Lines")})
{
}
QVariant DeleteDuplicateLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                         const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    if (startLine1 == endLine1)
        return QVariant();
    const QList<QByteArray> texts = lineTextsOf(editor, startLine1, endLine1);
    QSet<QByteArray> seen;
    QList<QByteArray> kept;
    for (const QByteArray &t : texts)
    {
        if (seen.contains(t))
            continue;
        seen.insert(t);
        kept.append(t);
    }
    if (kept.size() != texts.size())
        replaceLinesViaEdits(editor, startLine1, endLine1, kept);
    return QVariant();
}

// ---- ReverseLinesAction ----

ReverseLinesAction::ReverseLinesAction()
    : EditorAction({QStringLiteral("editor.action.reverseLines"), QStringLiteral("Reverse lines")})
{
}
QVariant ReverseLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                 const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    if (startLine1 == endLine1)
        return QVariant();
    QList<QByteArray> texts = lineTextsOf(editor, startLine1, endLine1);
    std::reverse(texts.begin(), texts.end());
    replaceLinesViaEdits(editor, startLine1, endLine1, texts);
    return QVariant();
}

// ---- TrimTrailingWhitespaceAction ----

TrimTrailingWhitespaceAction::TrimTrailingWhitespaceAction()
    : EditorAction({QStringLiteral("editor.action.trimTrailingWhitespace"), QStringLiteral("Trim Trailing Whitespace")})
{
}
QVariant TrimTrailingWhitespaceAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                           const QVariantMap &)
{
    // 对位基准 getModel().getLineCount() / pushUndoStop（清零 SCI_GETLINECOUNT /
    // SCI_BEGIN/ENDUNDOACTION，widget 内部 pushUndoStop 即 SCI_BEGINUNDOACTION）。
    const int total = editor->getModel()->getLineCount();
    bool changed = false;
    editor->pushUndoStop();
    for (int line = 0; line < total; ++line)
    {
        const int s = editor->getModel()->getOffsetAt(core::Position(line + 1, 1));
        const int e =
            editor->getModel()->getOffsetAt(core::Position(line + 1, editor->getModel()->getLineMaxColumn(line + 1)));
        const QByteArray text = editor->getModel()->getValue().toUtf8().mid(s, (e) - (s));
        int cut = text.size();
        while (cut > 0 && (text.at(cut - 1) == ' ' || text.at(cut - 1) == '\t'))
            --cut;
        if (cut != text.size())
        {
            replaceBytes(editor, s + cut, e, QByteArray());
            changed = true;
        }
    }
    editor->popUndoStop();
    return QVariant(changed);
}

// ---- DeleteLinesAction ----

DeleteLinesAction::DeleteLinesAction()
    : EditorAction({QStringLiteral("editor.action.deleteLines"), QStringLiteral("Delete Line")})
{
}
QVariant DeleteLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    const int total = editor->getModel()->getLineCount(); // 契约行计数（清零 SCI_GETLINECOUNT）
    int s = editor->getModel()->getOffsetAt(core::Position(startLine1, 1));
    int e = editor->getModel()->getOffsetAt(core::Position(endLine1, editor->getModel()->getLineMaxColumn(endLine1)));
    if (endLine1 < total)
        e = editor->getModel()->getOffsetAt(core::Position(endLine1 + 1, 1));
    else if (startLine1 > 1)
        s = editor->getModel()->getOffsetAt(
            core::Position(startLine1 - 1, editor->getModel()->getLineMaxColumn(startLine1 - 1)));
    replaceBytes(editor, s, e, QByteArray());
    setSelectionByLine(editor, qMin(startLine1, total));
    return QVariant();
}

// ---- IndentLinesAction / OutdentLinesAction ----

IndentLinesAction::IndentLinesAction()
    : EditorAction({QStringLiteral("editor.action.indentLines"), QStringLiteral("Indent Line")})
{
}
QVariant IndentLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                const QVariantMap &)
{
    // 对位基准 :615-617 pushUndoStop / TypeOperations.indent / pushUndoStop：
    // undo 走契约，逐行行首插入缩进单位经 executeEdits（清零 SCI_TAB）。
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    editor->pushUndoStop();
    indentLines(editor, startLine1, endLine1);
    editor->popUndoStop();
    return QVariant();
}

OutdentLinesAction::OutdentLinesAction()
    : EditorAction({QStringLiteral("editor.action.outdentLines"), QStringLiteral("Outdent Line")})
{
}
QVariant OutdentLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                 const QVariantMap &)
{
    // 对位基准 :641-643 pushUndoStop / TypeOperations.outdent / pushUndoStop：
    // undo 走契约，逐行行首删一个缩进单位经 executeEdits（清零 SCI_BACKTAB）。
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    editor->pushUndoStop();
    outdentLines(editor, startLine1, endLine1);
    editor->popUndoStop();
    return QVariant();
}

// ---- InsertLineBeforeAction / InsertLineAfterAction ----

InsertLineBeforeAction::InsertLineBeforeAction()
    : EditorAction({QStringLiteral("editor.action.insertLineBefore"), QStringLiteral("Insert Line Above")})
{
}
QVariant InsertLineBeforeAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                     const QVariantMap &)
{
    const int line1 = editor->getSelection().startLineNumber;
    const int pos = editor->getModel()->getOffsetAt(core::Position(line1, 1));
    replaceBytes(editor, pos, pos, QByteArray("\n"));
    setSelectionByLine(editor, line1);
    return QVariant();
}

InsertLineAfterAction::InsertLineAfterAction()
    : EditorAction({QStringLiteral("editor.action.insertLineAfter"), QStringLiteral("Insert Line Below")})
{
}
QVariant InsertLineAfterAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                    const QVariantMap &)
{
    const int line1 = editor->getSelection().startLineNumber;
    const int pos =
        editor->getModel()->getOffsetAt(core::Position(line1, editor->getModel()->getLineMaxColumn(line1))) +
        1; // 越过 EOL
    replaceBytes(editor, pos - 1, pos - 1, QByteArray("\n"));
    setSelectionByLine(editor, line1 + 1);
    return QVariant();
}

// ---- AbstractDeleteAllToBoundaryAction / DeleteAllLeftAction / DeleteAllRightAction ----

AbstractDeleteAllToBoundaryAction::AbstractDeleteAllToBoundaryAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant AbstractDeleteAllToBoundaryAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                                const QVariantMap &)
{
    // 对位 _getRangesToDelete：删至行首（左）/删整行内容（右）。
    // 经契约 getOffsetAt 取字节区间，走 executeEdits（清零 SCI_DELLINELEFT / SCI_DELLINERIGHT）。
    const auto model = editor->getModel();
    const int line = editor->currentLine();
    const int lineStart = model->getOffsetAt(core::Position(line, 1));
    const int caret = model->getOffsetAt(core::Position(line, editor->currentColumn()));
    const int lineEnd = model->getOffsetAt(core::Position(line, model->getLineMaxColumn(line)));
    if (m_left)
    {
        if (caret > lineStart)
            replaceBytes(editor, lineStart, caret, QByteArray());
    }
    else
    {
        if (lineEnd > lineStart)
            replaceBytes(editor, lineStart, lineEnd, QByteArray());
    }
    return QVariant();
}

DeleteAllLeftAction::DeleteAllLeftAction()
    : AbstractDeleteAllToBoundaryAction({QStringLiteral("deleteAllLeft"), QStringLiteral("Delete All Left")})
{
    m_left = true;
}

DeleteAllRightAction::DeleteAllRightAction()
    : AbstractDeleteAllToBoundaryAction({QStringLiteral("deleteAllRight"), QStringLiteral("Delete All Right")})
{
    m_left = false;
}

// ---- JoinLinesAction ----

JoinLinesAction::JoinLinesAction()
    : EditorAction({QStringLiteral("editor.action.joinLines"), QStringLiteral("Join Lines")})
{
}
QVariant JoinLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    if (startLine1 == endLine1)
        endLine1 += 1;
    const int total = editor->getModel()->getLineCount(); // 契约行计数（清零 SCI_GETLINECOUNT）
    if (endLine1 > total)
        return QVariant();
    // 对位基准 JoinLinesCommand：首行保留，后续行 trim 前后空白后以单空格连接，
    // 走 executeEdits（清零 SCI_SETTARGETRANGE / SCI_LINESJOIN）。
    const QList<QByteArray> texts = lineTextsOf(editor, startLine1, endLine1);
    QByteArray joined = texts.value(0);
    for (int i = 1; i < texts.size(); ++i)
        joined += QByteArray(" ") + texts.at(i).trimmed();
    replaceLinesViaEdits(editor, startLine1, endLine1, {joined});
    return QVariant();
}

// ---- TransposeAction ----

TransposeAction::TransposeAction()
    : EditorAction(
          {QStringLiteral("editor.action.transpose"), QStringLiteral("Transpose Characters around the Cursor")})
{
}
QVariant TransposeAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &)
{
    // 对位基准 transpose.ts:60-78：光标字节位与所在行经契约 getOffsetAt/getPositionAt
    // 取得（清零 SCI_GETCURRENTPOS / SCI_LINEFROMPOSITION / SCI_SETSEL）。
    const core::Position caretPosition = editor->getSelection().getPosition();
    const int caret = editor->getModel()->getOffsetAt(caretPosition);
    const int line1 = caretPosition.lineNumber;
    const int lineStart = editor->getModel()->getOffsetAt(core::Position(line1, 1));
    if (caret <= lineStart)
        return QVariant();
    const QByteArray prev = editor->getModel()->getValue().toUtf8().mid(caret - 1, (caret) - (caret - 1));
    const QByteArray cur = editor->getModel()->getValue().toUtf8().mid(caret, (caret + 1) - (caret));
    if (cur.isEmpty())
        return QVariant();
    editor->pushUndoStop(); // 对位基准 :69 pushUndoStop（清零 SCI_BEGIN/ENDUNDOACTION）
    replaceBytes(editor, caret - 1, caret + 1, cur + prev);
    editor->popUndoStop();
    editor->setPosition(editor->getModel()->getPositionAt(caret + 1)); // 置位走契约
    return QVariant();
}

// ---- BackwardsCompatibleRegExp ----

BackwardsCompatibleRegExp::BackwardsCompatibleRegExp(QString pattern, QString flags)
    : m_pattern(std::move(pattern)), m_flags(std::move(flags))
{
}
const QRegularExpression *BackwardsCompatibleRegExp::get() const
{
    if (!m_actual.has_value())
    {
        const QRegularExpression::PatternOptions opts = m_flags.contains(QLatin1Char('i'))
                                                            ? QRegularExpression::CaseInsensitiveOption
                                                            : QRegularExpression::NoPatternOption;
        QRegularExpression re(m_pattern, opts);
        if (re.isValid())
            m_actual = std::move(re);
    }
    return m_actual.has_value() ? &*m_actual : nullptr;
}
bool BackwardsCompatibleRegExp::isSupported() const { return get() != nullptr; }

// ---- AbstractCaseAction + 大小写动作 ----

AbstractCaseAction::AbstractCaseAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant AbstractCaseAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                 const QVariantMap &)
{
    // 对位基准 :1117-1138：空选区取光标处词区间（getConfiguredWordAtPosition →
    // wordRange），非空选区用 selection；末尾 pushUndoStop + executeEdits + pushUndoStop。
    int s = 0;
    int e = 0;
    s = editor->getModel()->getOffsetAt(editor->getSelection().getStartPosition());
    e = editor->getModel()->getOffsetAt(editor->getSelection().getEndPosition());
    if (s == e)
    {
        // 词查询走契约 ITextModel.getWordAtPosition（清零 SCI_WORDSTARTPOSITION /
        // SCI_WORDENDPOSITION），词的 1 基列经 getOffsetAt 换回字节位。
        const core::Position cursor = editor->getModel()->getPositionAt(s);
        const auto word = editor->getModel()->getWordAtPosition(cursor);
        if (word.has_value())
        {
            s = editor->getModel()->getOffsetAt(core::Position(cursor.lineNumber, word->startColumn));
            e = editor->getModel()->getOffsetAt(core::Position(cursor.lineNumber, word->endColumn));
        }
    }
    const QByteArray text = editor->getModel()->getValue().toUtf8().mid(s, (e) - (s));
    const QByteArray languageId = editor->languageId().toUtf8();
    editor->pushUndoStop(); // 对位基准 :1141（清零 SCI_BEGIN/ENDUNDOACTION 由 replaceRange 承担）
    const int caret = replaceBytes(editor, s, e, _modifyText(text, languageId));
    editor->popUndoStop();
    editor->setPosition(editor->getModel()->getPositionAt(caret)); // 置位走契约（清零 SCI_SETSEL）
    return QVariant();
}

UpperCaseAction::UpperCaseAction()
    : AbstractCaseAction(
          {QStringLiteral("editor.action.transformToUppercase"), QStringLiteral("Transform to Uppercase")})
{
}
QByteArray UpperCaseAction::_modifyText(const QByteArray &text, const QByteArray &) const { return upperCase(text); }

LowerCaseAction::LowerCaseAction()
    : AbstractCaseAction(
          {QStringLiteral("editor.action.transformToLowercase"), QStringLiteral("Transform to Lowercase")})
{
}
QByteArray LowerCaseAction::_modifyText(const QByteArray &text, const QByteArray &) const { return lowerCase(text); }

TitleCaseAction::TitleCaseAction()
    : AbstractCaseAction(
          {QStringLiteral("editor.action.transformToTitlecase"), QStringLiteral("Transform to Title Case")})
{
}
QByteArray TitleCaseAction::_modifyText(const QByteArray &text, const QByteArray &) const { return titleCase(text); }

SnakeCaseAction::SnakeCaseAction()
    : AbstractCaseAction(
          {QStringLiteral("editor.action.transformToSnakecase"), QStringLiteral("Transform to Snake Case")})
{
}
QByteArray SnakeCaseAction::_modifyText(const QByteArray &text, const QByteArray &) const { return snakeCase(text); }

CamelCaseAction::CamelCaseAction()
    : AbstractCaseAction(
          {QStringLiteral("editor.action.transformToCamelcase"), QStringLiteral("Transform to Camel Case")})
{
}
QByteArray CamelCaseAction::_modifyText(const QByteArray &text, const QByteArray &) const
{
    return camelCase(text, false);
}

PascalCaseAction::PascalCaseAction()
    : AbstractCaseAction(
          {QStringLiteral("editor.action.transformToPascalcase"), QStringLiteral("Transform to Pascal Case")})
{
}
QByteArray PascalCaseAction::_modifyText(const QByteArray &text, const QByteArray &) const
{
    return camelCase(text, true);
}

const BackwardsCompatibleRegExp &KebabCaseAction::caseBoundary()
{
    static const BackwardsCompatibleRegExp v(QStringLiteral("(\\p{Ll})(\\p{Lu})"), QStringLiteral("gmu"));
    return v;
}
const BackwardsCompatibleRegExp &KebabCaseAction::singleLetters()
{
    static const BackwardsCompatibleRegExp v(QStringLiteral("(\\p{Lu}|\\p{N})(\\p{Lu}\\p{Ll})"), QStringLiteral("gmu"));
    return v;
}
const BackwardsCompatibleRegExp &KebabCaseAction::underscoreBoundary()
{
    static const BackwardsCompatibleRegExp v(QStringLiteral("(\\S)(_)(\\S)"), QStringLiteral("gm"));
    return v;
}

KebabCaseAction::KebabCaseAction()
    : AbstractCaseAction(
          {QStringLiteral("editor.action.transformToKebabcase"), QStringLiteral("Transform to Kebab Case")})
{
}
bool KebabCaseAction::isSupported()
{
    return caseBoundary().isSupported() && singleLetters().isSupported() && underscoreBoundary().isSupported();
}
QByteArray KebabCaseAction::_modifyText(const QByteArray &text, const QByteArray &) const { return kebabCase(text); }

// ---- 注册器（对位基准模块顶层 registerEditorAction）----
namespace {
struct LinesOperationsRegistrar
{
    LinesOperationsRegistrar()
    {
        static CopyLinesUpAction copyUp;
        static CopyLinesDownAction copyDown;
        static DuplicateSelectionAction duplicateSelection;
        static MoveLinesUpAction moveUp;
        static MoveLinesDownAction moveDown;
        static SortLinesAscendingAction sortAsc;
        static SortLinesDescendingAction sortDesc;
        static DeleteDuplicateLinesAction removeDuplicate;
        static ReverseLinesAction reverseLines;
        static TrimTrailingWhitespaceAction trim;
        static DeleteLinesAction deleteLines;
        static IndentLinesAction indent;
        static OutdentLinesAction outdent;
        static InsertLineBeforeAction insertBefore;
        static InsertLineAfterAction insertAfter;
        static DeleteAllLeftAction deleteAllLeft;
        static DeleteAllRightAction deleteAllRight;
        static JoinLinesAction joinLines;
        static TransposeAction transpose;
        static UpperCaseAction upper;
        static LowerCaseAction lower;
        static TitleCaseAction title;
        static SnakeCaseAction snake;
        static CamelCaseAction camel;
        static PascalCaseAction pascal;
        static KebabCaseAction kebab;

        registerEditorAction(&copyUp);
        registerEditorAction(&copyDown);
        registerEditorAction(&duplicateSelection);
        registerEditorAction(&moveUp);
        registerEditorAction(&moveDown);
        registerEditorAction(&sortAsc);
        registerEditorAction(&sortDesc);
        registerEditorAction(&removeDuplicate);
        registerEditorAction(&reverseLines);
        registerEditorAction(&trim);
        registerEditorAction(&deleteLines);
        registerEditorAction(&indent);
        registerEditorAction(&outdent);
        registerEditorAction(&insertBefore);
        registerEditorAction(&insertAfter);
        registerEditorAction(&deleteAllLeft);
        registerEditorAction(&deleteAllRight);
        registerEditorAction(&joinLines);
        registerEditorAction(&transpose);
        registerEditorAction(&upper);
        registerEditorAction(&lower);
        registerEditorAction(&title);
        registerEditorAction(&snake);
        registerEditorAction(&camel);
        registerEditorAction(&pascal);
        registerEditorAction(&kebab);
    }
};

const LinesOperationsRegistrar s_linesOperationsRegistrar; // NOLINT(bugprone-throwing-static-initialization)
} // namespace

} // namespace nextpilot::plotscope::editor
