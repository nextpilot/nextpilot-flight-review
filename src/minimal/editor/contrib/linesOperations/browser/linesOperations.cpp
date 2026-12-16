#include "editor/contrib/linesOperations/browser/linesOperations.h"

#include <QCollator>
#include <QRegularExpression>
#include <QSet>

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 选区覆盖的行闭区间（1 基；无选区时为光标所在行）。
void selectionLinesRange(ScintillaEditorWidget *editor, int &startLine1, int &endLine1)
{
    int s = 0;
    int e = 0;
    scintillaEdit::selectionRange(editor, s, e);
    const int startLine = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, s)) + 1;
    const int endLine = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, e)) + 1;
    startLine1 = startLine;
    endLine1 = endLine;
}

void setSelectionByLine(ScintillaEditorWidget *editor, int line1)
{
    editor->send(SCI_SETSEL, -1, editor->send(SCI_POSITIONFROMLINE, line1 - 1));
}

} // namespace

QCollator sortLinesCollator()
{
    // 对位 sortLinesCommand.ts:14 `new Collator()`：区域感知比较器。
    return QCollator();
}

namespace {

// AbstractCopyLinesAction（linesOperations.ts:33）：复制选区行（up: 插到上方并定位上行，
// down: 插到下方并定位下行）。
class CopyLinesAction : public EditorAction
{
public:
    CopyLinesAction(bool up)
        : EditorAction({up ? QStringLiteral("editor.action.copyLinesUpAction")
                           : QStringLiteral("editor.action.copyLinesDownAction"),
                        up ? QStringLiteral("Copy Line Up") : QStringLiteral("Copy Line Down")}),
          m_up(up)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        int startLine1 = 0;
        int endLine1 = 0;
        selectionLinesRange(editor, startLine1, endLine1);
        const QList<QByteArray> texts = scintillaEdit::lineTexts(editor, startLine1, endLine1);
        QList<QByteArray> duplicated = texts + texts; // 复制一份
        if (m_up)
        {
            // up：复制块插到原块上方（对位 copyLinesCommand :66 inSelection=false 向上语义）
            scintillaEdit::replaceLines(editor, startLine1, endLine1, duplicated);
            setSelectionByLine(editor, startLine1); // 光标定位到复制出的首行
        }
        else
        {
            // down：复制块插到原块下方（基准 :66 向下语义，光标定位复制块首行）
            duplicated = texts + texts;
            scintillaEdit::replaceLines(editor, startLine1, endLine1, duplicated);
            setSelectionByLine(editor, startLine1 + texts.size());
        }
        return QVariant();
    }

private:
    bool m_up;
};

// DuplicateSelectionAction（linesOperations.ts:124）
class DuplicateSelectionAction final : public EditorAction
{
public:
    DuplicateSelectionAction()
        : EditorAction({QStringLiteral("editor.action.duplicateSelection"), QStringLiteral("Duplicate Selection")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :137-165：无选区=复制整行；有选区=复制选区文本插到选区尾部。
        // SCI_SELECTIONDUPLICATE 即该语义（Scintilla 载体原语）。
        editor->send(SCI_SELECTIONDUPLICATE);
        return QVariant();
    }
};

// AbstractMoveLinesAction（linesOperations.ts:167）
class MoveLinesAction : public EditorAction
{
public:
    MoveLinesAction(bool up)
        : EditorAction({up ? QStringLiteral("editor.action.moveLinesUpAction")
                           : QStringLiteral("editor.action.moveLinesDownAction"),
                        up ? QStringLiteral("Move Line Up") : QStringLiteral("Move Line Down")}),
          m_up(up)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :203-237 + moveLinesCommand：平移选区行。SCI_MOVESELECTEDLINESUP/DOWN
        // 承载；移动后按新邻居行缩进重排（头注 2 gap 清理补录——moveLinesCommand
        // autoIndent 语义的基本承载：取目标位置邻行前导空白回填）。
        const int selStartLine =
            static_cast<int>(editor->send(SCI_LINEFROMPOSITION, editor->send(SCI_GETSELECTIONSTART)));
        const int selEndLine =
            static_cast<int>(editor->send(SCI_LINEFROMPOSITION, editor->send(SCI_GETSELECTIONEND)));
        editor->send(SCI_BEGINUNDOACTION);
        editor->send(m_up ? SCI_MOVESELECTEDLINESUP : SCI_MOVESELECTEDLINESDOWN);
        reindentMovedLines(editor, selStartLine, selEndLine, m_up);
        editor->send(SCI_ENDUNDOACTION);
        return QVariant();
    }

private:
    // 对位 moveLinesCommand.getIndentAdjustment/edit 学面（autoIndent 语义基本承载）：
    // 移动后的行以目的位置邻行的前导空白重排。
    static void reindentMovedLines(ScintillaEditorWidget *editor, int selStartLine, int selEndLine,
                                   bool up)
    {
        const int movedFirst = up ? selStartLine - 1 : selStartLine + 1;
        const int movedLast = up ? selEndLine - 1 : selEndLine + 1;
        const int neighbor = up ? movedFirst + 1 : movedFirst - 1;
        if (neighbor < 0 || neighbor > static_cast<int>(editor->send(SCI_GETLINECOUNT)) - 1)
            return;
        const QByteArray neighborIndent = leadingWhitespace(editor, neighbor);
        for (int line = qMin(movedFirst, movedLast); line <= qMax(movedFirst, movedLast); ++line)
        {
            if (line < 0 || line > static_cast<int>(editor->send(SCI_GETLINECOUNT)) - 1)
                continue;
            replaceLeadingWhitespace(editor, line, neighborIndent);
        }
    }

    static QByteArray leadingWhitespace(ScintillaEditorWidget *editor, int line)
    {
        const int len = static_cast<int>(editor->send(SCI_LINELENGTH, line));
        QByteArray buf(len, '\0');
        editor->send(SCI_GETLINE, line, reinterpret_cast<sptr_t>(buf.data()));
        buf.truncate(len);
        int i = 0;
        for (; i < buf.size(); ++i)
        {
            if (buf.at(i) != ' ' && buf.at(i) != '\t')
                break;
        }
        return buf.left(i);
    }

    static void replaceLeadingWhitespace(ScintillaEditorWidget *editor, int line,
                                         const QByteArray &indent)
    {
        const int lineStart = static_cast<int>(editor->send(SCI_POSITIONFROMLINE, line));
        const QByteArray current = leadingWhitespace(editor, line);
        if (current == indent)
            return;
        scintillaEdit::replaceRange(editor, lineStart, lineStart + current.size(), indent);
    }

    bool m_up;
};

// AbstractSortLinesAction（linesOperations.ts:239）：仅对多于一行的选区排序（基准 :252-258）。
class SortLinesAction : public EditorAction
{
public:
    SortLinesAction(bool descending)
        : EditorAction({descending ? QStringLiteral("editor.action.sortLinesDescending")
                                   : QStringLiteral("editor.action.sortLinesAscending"),
                        descending ? QStringLiteral("Sort Lines Descending") : QStringLiteral("Sort Lines Ascending")}),
          m_descending(descending)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        int startLine1 = 0;
        int endLine1 = 0;
        selectionLinesRange(editor, startLine1, endLine1);
        if (startLine1 == endLine1)
            return QVariant(); // 基准 :252：单行选区无操作
        QList<QByteArray> texts = scintillaEdit::lineTexts(editor, startLine1, endLine1);
        QCollator collator = sortLinesCollator();
        std::stable_sort(texts.begin(), texts.end(), [&collator, this](const QByteArray &a, const QByteArray &b) {
            const int cmp = collator.compare(QString::fromUtf8(a), QString::fromUtf8(b));
            return m_descending ? cmp > 0 : cmp < 0;
        });
        scintillaEdit::replaceLines(editor, startLine1, endLine1, texts);
        return QVariant();
    }

private:
    bool m_descending;
};

// DeleteDuplicateLinesAction（linesOperations.ts:298）
class DeleteDuplicateLinesAction final : public EditorAction
{
public:
    DeleteDuplicateLinesAction()
        : EditorAction({QStringLiteral("editor.action.removeDuplicateLines"), QStringLiteral("Delete Duplicate Lines")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :313-369：仅多行选区；去重保留首次出现（基准:同序遍历+seen 集合）。
        int startLine1 = 0;
        int endLine1 = 0;
        selectionLinesRange(editor, startLine1, endLine1);
        if (startLine1 == endLine1)
            return QVariant();
        QList<QByteArray> texts = scintillaEdit::lineTexts(editor, startLine1, endLine1);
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
            scintillaEdit::replaceLines(editor, startLine1, endLine1, kept);
        return QVariant();
    }
};

// ReverseLinesAction（linesOperations.ts:374）
class ReverseLinesAction final : public EditorAction
{
public:
    ReverseLinesAction() : EditorAction({QStringLiteral("editor.action.reverseLines"), QStringLiteral("Reverse lines")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        int startLine1 = 0;
        int endLine1 = 0;
        selectionLinesRange(editor, startLine1, endLine1);
        if (startLine1 == endLine1)
            return QVariant(); // 基准 :388：单行无操作
        QList<QByteArray> texts = scintillaEdit::lineTexts(editor, startLine1, endLine1);
        std::reverse(texts.begin(), texts.end());
        scintillaEdit::replaceLines(editor, startLine1, endLine1, texts);
        return QVariant();
    }
};

// TrimTrailingWhitespaceAction（linesOperations.ts:454）
class TrimTrailingWhitespaceAction final : public EditorAction
{
public:
    TrimTrailingWhitespaceAction()
        : EditorAction(
              {QStringLiteral("editor.action.trimTrailingWhitespace"), QStringLiteral("Trim Trailing Whitespace")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :465-505：全文档逐行去尾随空白（args.reason='auto-save' 载体同参但无行为差异）。
        const sptr_t total = editor->send(SCI_GETLINECOUNT);
        bool changed = false;
        editor->send(SCI_BEGINUNDOACTION);
        for (sptr_t line = 0; line < total; ++line)
        {
            const int s = scintillaEdit::lineStartPos(editor, static_cast<int>(line) + 1);
            const int e = scintillaEdit::lineEndPos(editor, static_cast<int>(line) + 1);
            const QByteArray text = scintillaEdit::rangeText(editor, s, e);
            int cut = text.size();
            while (cut > 0 && (text.at(cut - 1) == ' ' || text.at(cut - 1) == '\t'))
                --cut;
            if (cut != text.size())
            {
                scintillaEdit::replaceRange(editor, s + cut, e, QByteArray());
                changed = true;
            }
        }
        editor->send(SCI_ENDUNDOACTION);
        return QVariant(changed);
    }
};

// DeleteLinesAction（linesOperations.ts:507）
class DeleteLinesAction final : public EditorAction
{
public:
    DeleteLinesAction() : EditorAction({QStringLiteral("editor.action.deleteLines"), QStringLiteral("Delete Line")}) {}
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :519-546：删除选区行（连带行 EOL；文档末行则连同前导 EOL）。
        int startLine1 = 0;
        int endLine1 = 0;
        selectionLinesRange(editor, startLine1, endLine1);
        const sptr_t total = editor->send(SCI_GETLINECOUNT);
        int s = scintillaEdit::lineStartPos(editor, startLine1);
        int e = scintillaEdit::lineEndPos(editor, endLine1);
        if (endLine1 < static_cast<int>(total))
            e = scintillaEdit::lineStartPos(editor, endLine1 + 1); // 吞掉末行 EOL
        else if (startLine1 > 1)
            s = scintillaEdit::lineEndPos(editor, startLine1 - 1); // 末行场景改吞前导 EOL
        scintillaEdit::replaceRange(editor, s, e, QByteArray());
        setSelectionByLine(editor, qMin(startLine1, static_cast<int>(total)));
        return QVariant();
    }
};

// IndentLinesAction / OutdentLinesAction（linesOperations.ts:611/:637）
class IndentLinesAction final : public EditorAction
{
public:
    IndentLinesAction(bool indent)
        : EditorAction(
              {indent ? QStringLiteral("editor.action.indentLines") : QStringLiteral("editor.action.outdentLines"),
               indent ? QStringLiteral("Indent Line") : QStringLiteral("Outdent Line")}),
          m_indent(indent)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :625-635（TypeOperations.indent/outdent）：选区行缩进/反缩进。
        // SCI_TAB/SCI_BACKTAB 为 Scintilla 同语义原语（含选区行整体缩放）。
        editor->send(SCI_BEGINUNDOACTION);
        editor->send(m_indent ? SCI_TAB : SCI_BACKTAB);
        editor->send(SCI_ENDUNDOACTION);
        return QVariant();
    }

private:
    bool m_indent;
};

// InsertLineBeforeAction / InsertLineAfterAction（linesOperations.ts:657/:683）
class InsertLineAction final : public EditorAction
{
public:
    InsertLineAction(bool before)
        : EditorAction({before ? QStringLiteral("editor.action.insertLineBefore")
                               : QStringLiteral("editor.action.insertLineAfter"),
                        before ? QStringLiteral("Insert Line Above") : QStringLiteral("Insert Line Below")}),
          m_before(before)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 EnterOperation.lineInsertBefore/After：当前行前/后插空行，光标落空行。
        int line1 = editor->getSelection().startLineNumber;
        int pos = m_before ? scintillaEdit::lineStartPos(editor, line1)
                           : scintillaEdit::lineEndPos(editor, line1) + 1; // +1 越过 EOL
        if (m_before)
        {
            const int ins = scintillaEdit::replaceRange(editor, pos, pos, QByteArray("\n"));
            Q_UNUSED(ins);
            setSelectionByLine(editor, line1);
        }
        else
        {
            scintillaEdit::replaceRange(editor, pos - 1, pos - 1, QByteArray("\n"));
            setSelectionByLine(editor, line1 + 1);
        }
        return QVariant();
    }

private:
    bool m_before;
};

// DeleteAllLeftAction / DeleteAllRightAction（linesOperations.ts:752/:830）
class DeleteAllToBoundaryAction final : public EditorAction
{
public:
    DeleteAllToBoundaryAction(bool left)
        : EditorAction({left ? QStringLiteral("deleteAllLeft") : QStringLiteral("deleteAllRight"),
                        left ? QStringLiteral("Delete All Left") : QStringLiteral("Delete All Right")}),
          m_left(left)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 AbstractDeleteAllToBoundaryAction：光标到行首/行末全删（有选区时先删选区，
        // SCI_DELLINELEFT/RIGHT 为同语义原语）。
        editor->send(SCI_DELLINELEFT);
        if (!m_left)
            editor->send(SCI_DELLINERIGHT);
        return QVariant();
    }

private:
    bool m_left;
};

// JoinLinesAction（linesOperations.ts:897）
class JoinLinesAction final : public EditorAction
{
public:
    JoinLinesAction() : EditorAction({QStringLiteral("editor.action.joinLines"), QStringLiteral("Join Lines")}) {}
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :912-1055：合并选区行（单行时合并下一行），分隔符按基准：" "
        // （单空格）。SCI_LINESJOIN 承载。
        int startLine1 = 0;
        int endLine1 = 0;
        selectionLinesRange(editor, startLine1, endLine1);
        if (startLine1 == endLine1)
            endLine1 += 1; // 基准 :936：单行选区扩展到下一行
        const sptr_t total = editor->send(SCI_GETLINECOUNT);
        if (endLine1 > static_cast<int>(total))
            return QVariant();
        editor->send(SCI_SETTARGETRANGE, scintillaEdit::lineStartPos(editor, startLine1),
                     scintillaEdit::lineEndPos(editor, endLine1));
        editor->send(SCI_LINESJOIN);
        return QVariant();
    }
};

// TransposeAction（linesOperations.ts:1057）
class TransposeAction final : public EditorAction
{
public:
    TransposeAction()
        : EditorAction(
              {QStringLiteral("editor.action.transpose"), QStringLiteral("Transpose Characters around the Cursor")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :1068-1113：光标处交换前后字符（行首/空文档无操作；选区语义多光标不承载——头注 3）。
        const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        const int line1 = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, caret)) + 1;
        const int lineStart = scintillaEdit::lineStartPos(editor, line1);
        if (caret <= lineStart)
            return QVariant(); // 基准 :1077：行首无操作
        const QByteArray prev = scintillaEdit::rangeText(editor, caret - 1, caret);
        const QByteArray cur = scintillaEdit::rangeText(editor, caret, caret + 1);
        if (cur.isEmpty())
            return QVariant(); // 行末：基准 :1100 将光标前移一格，不交换
        editor->send(SCI_BEGINUNDOACTION);
        scintillaEdit::replaceRange(editor, caret - 1, caret + 1, cur + prev);
        editor->send(SCI_ENDUNDOACTION);
        editor->send(SCI_SETSEL, caret + 1, caret + 1);
        return QVariant();
    }
};

// ---- AbstractCaseAction（linesOperations.ts:1115）----

QByteArray upperCase(const QByteArray &text) { return QString::fromUtf8(text).toUpper().toUtf8(); }

QByteArray lowerCase(const QByteArray &text) { return QString::fromUtf8(text).toLower().toUtf8(); }

// TitleCaseAction（:1216）：词首大写（词界按基准 :1195 的空白/符号切分）。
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

// SnakeCaseAction（:1240）：camel 边界下划线化 + 全小写。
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

// CamelCaseAction（:1271）：按空白/符号词界转 camel（首词小写、后续词首大写）。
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
        {
            wordStart = true;
        }
    }
    return out.toUtf8();
}

class CaseAction : public EditorAction
{
public:
    enum Kind
    {
        Upper,
        Lower,
        Title,
        Snake,
        Camel,
        Pascal
    };
    CaseAction(Kind kind) : EditorAction({idFor(kind), labelFor(kind)}), m_kind(kind) {}
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :1125-1153：选区文本替换；无选区扩展成词（基准 :1130 selection 默认整词）。
        int s = 0;
        int e = 0;
        scintillaEdit::selectionRange(editor, s, e);
        if (s == e)
        {
            const int ws = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, s, true));
            const int we = static_cast<int>(editor->send(SCI_WORDENDPOSITION, s, true));
            s = ws;
            e = we;
        }
        const QByteArray text = scintillaEdit::rangeText(editor, s, e);
        QByteArray out;
        switch (m_kind)
        {
            case Upper: out = upperCase(text); break;
            case Lower: out = lowerCase(text); break;
            case Title: out = titleCase(text); break;
            case Snake: out = snakeCase(text); break;
            case Camel: out = camelCase(text, false); break;
            case Pascal: out = camelCase(text, true); break;
        }
        const int caret = scintillaEdit::replaceRange(editor, s, e, out);
        editor->send(SCI_SETSEL, caret, caret);
        return QVariant();
    }

private:
    static QString idFor(Kind kind)
    {
        switch (kind)
        {
            case Upper: return QStringLiteral("editor.action.transformToUppercase");
            case Lower: return QStringLiteral("editor.action.transformToLowercase");
            case Title: return QStringLiteral("editor.action.transformToTitlecase");
            case Snake: return QStringLiteral("editor.action.transformToSnakecase");
            case Camel: return QStringLiteral("editor.action.transformToCamelcase");
            case Pascal: return QStringLiteral("editor.action.transformToPascalcase");
        }
        return QString();
    }
    static QString labelFor(Kind kind)
    {
        switch (kind)
        {
            case Upper: return QStringLiteral("Transform to Uppercase");
            case Lower: return QStringLiteral("Transform to Lowercase");
            case Title: return QStringLiteral("Transform to Title Case");
            case Snake: return QStringLiteral("Transform to Snake Case");
            case Camel: return QStringLiteral("Transform to Camel Case");
            case Pascal: return QStringLiteral("Transform to Pascal Case");
        }
        return QString();
    }
    Kind m_kind;
};

// ---- 注册器（对位基准模块顶层 registerEditorAction）----
struct LinesOperationsRegistrar
{
    LinesOperationsRegistrar()
    {
        static CopyLinesAction copyUp(true);
        static CopyLinesAction copyDown(false);
        static DuplicateSelectionAction duplicateSelection;
        static MoveLinesAction moveUp(true);
        static MoveLinesAction moveDown(false);
        static SortLinesAction sortAsc(false);
        static SortLinesAction sortDesc(true);
        static DeleteDuplicateLinesAction removeDuplicate;
        static ReverseLinesAction reverseLines;
        static TrimTrailingWhitespaceAction trim;
        static DeleteLinesAction deleteLines;
        static IndentLinesAction indent(true);
        static IndentLinesAction outdent(false);
        static InsertLineAction insertBefore(true);
        static InsertLineAction insertAfter(false);
        static DeleteAllToBoundaryAction deleteAllLeft(true);
        static DeleteAllToBoundaryAction deleteAllRight(false);
        static JoinLinesAction joinLines;
        static TransposeAction transpose;
        static CaseAction upper(CaseAction::Upper);
        static CaseAction lower(CaseAction::Lower);
        static CaseAction title(CaseAction::Title);
        static CaseAction snake(CaseAction::Snake);
        static CaseAction camel(CaseAction::Camel);
        static CaseAction pascal(CaseAction::Pascal);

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
    }
};

const LinesOperationsRegistrar s_linesOperationsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
