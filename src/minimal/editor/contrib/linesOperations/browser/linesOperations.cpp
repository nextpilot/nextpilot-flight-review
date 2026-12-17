#include "editor/contrib/linesOperations/browser/linesOperations.h"

#include <QApplication>
#include <QCollator>

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 selection 起始行：把 [s,e) 位置区间映射到 1 基行区间。
void selectionLinesRange(ScintillaEditorWidget *editor, int &startLine1, int &endLine1)
{
    int s = 0;
    int e = 0;
    scintillaEdit::selectionRange(editor, s, e);
    startLine1 = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, s)) + 1;
    endLine1 = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, e)) + 1;
}

void setSelectionByLine(ScintillaEditorWidget *editor, int line1)
{
    editor->send(SCI_SETSEL, -1, editor->send(SCI_POSITIONFROMLINE, line1 - 1));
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

QVariant AbstractCopyLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                      const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    const QList<QByteArray> texts = scintillaEdit::lineTexts(editor, startLine1, endLine1);
    QList<QByteArray> duplicated = texts + texts;
    scintillaEdit::replaceLines(editor, startLine1, endLine1, duplicated);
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
QVariant DuplicateSelectionAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                       const QVariantMap &)
{
    editor->send(SCI_SELECTIONDUPLICATE);
    return QVariant();
}

// ---- AbstractMoveLinesAction / MoveLinesUpAction / MoveLinesDownAction ----

AbstractMoveLinesAction::AbstractMoveLinesAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant AbstractMoveLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                      const QVariantMap &)
{
    const int selStartLine = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, editor->send(SCI_GETSELECTIONSTART)));
    const int selEndLine = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, editor->send(SCI_GETSELECTIONEND)));
    editor->send(SCI_BEGINUNDOACTION);
    editor->send(m_up ? SCI_MOVESELECTEDLINESUP : SCI_MOVESELECTEDLINESDOWN);
    reindentMovedLines(editor, selStartLine, selEndLine, m_up);
    editor->send(SCI_ENDUNDOACTION);
    return QVariant();
}

void AbstractMoveLinesAction::reindentMovedLines(ScintillaEditorWidget *editor, int selStartLine, int selEndLine,
                                                 bool up)
{
    const int movedFirst = up ? selStartLine - 1 : selStartLine + 1;
    const int movedLast = up ? selEndLine - 1 : selEndLine + 1;
    const int neighbor = up ? movedFirst + 1 : movedFirst - 1;
    if (neighbor < 0 || neighbor > static_cast<int>(editor->send(SCI_GETLINECOUNT)) - 1)
        return;
    const int len = static_cast<int>(editor->send(SCI_LINELENGTH, neighbor));
    QByteArray buf(len, '\0');
    editor->send(SCI_GETLINE, neighbor, reinterpret_cast<sptr_t>(buf.data()));
    buf.truncate(len);
    int indentEnd = 0;
    for (; indentEnd < buf.size(); ++indentEnd)
        if (buf.at(indentEnd) != ' ' && buf.at(indentEnd) != '\t')
            break;
    const QByteArray neighborIndent = buf.left(indentEnd);
    for (int line = qMin(movedFirst, movedLast); line <= qMax(movedFirst, movedLast); ++line)
    {
        if (line < 0 || line > static_cast<int>(editor->send(SCI_GETLINECOUNT)) - 1)
            continue;
        const int lineStart = static_cast<int>(editor->send(SCI_POSITIONFROMLINE, line));
        const int llen = static_cast<int>(editor->send(SCI_LINELENGTH, line));
        QByteArray lbuf(llen, '\0');
        editor->send(SCI_GETLINE, line, reinterpret_cast<sptr_t>(lbuf.data()));
        lbuf.truncate(llen);
        int curEnd = 0;
        for (; curEnd < lbuf.size(); ++curEnd)
            if (lbuf.at(curEnd) != ' ' && lbuf.at(curEnd) != '\t')
                break;
        const QByteArray current = lbuf.left(curEnd);
        if (current != neighborIndent)
            scintillaEdit::replaceRange(editor, lineStart, lineStart + current.size(), neighborIndent);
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

QVariant AbstractSortLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                      const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    if (startLine1 == endLine1)
        return QVariant();
    QList<QByteArray> texts = scintillaEdit::lineTexts(editor, startLine1, endLine1);
    QCollator collator = sortLinesCollator();
    std::stable_sort(texts.begin(), texts.end(), [&collator, this](const QByteArray &a, const QByteArray &b) {
        const int cmp = collator.compare(QString::fromUtf8(a), QString::fromUtf8(b));
        return m_descending ? cmp > 0 : cmp < 0;
    });
    scintillaEdit::replaceLines(editor, startLine1, endLine1, texts);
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
QVariant DeleteDuplicateLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                         const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    if (startLine1 == endLine1)
        return QVariant();
    const QList<QByteArray> texts = scintillaEdit::lineTexts(editor, startLine1, endLine1);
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

// ---- ReverseLinesAction ----

ReverseLinesAction::ReverseLinesAction()
    : EditorAction({QStringLiteral("editor.action.reverseLines"), QStringLiteral("Reverse lines")})
{
}
QVariant ReverseLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                 const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    if (startLine1 == endLine1)
        return QVariant();
    QList<QByteArray> texts = scintillaEdit::lineTexts(editor, startLine1, endLine1);
    std::reverse(texts.begin(), texts.end());
    scintillaEdit::replaceLines(editor, startLine1, endLine1, texts);
    return QVariant();
}

// ---- TrimTrailingWhitespaceAction ----

TrimTrailingWhitespaceAction::TrimTrailingWhitespaceAction()
    : EditorAction({QStringLiteral("editor.action.trimTrailingWhitespace"), QStringLiteral("Trim Trailing Whitespace")})
{
}
QVariant TrimTrailingWhitespaceAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                           const QVariantMap &)
{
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

// ---- DeleteLinesAction ----

DeleteLinesAction::DeleteLinesAction()
    : EditorAction({QStringLiteral("editor.action.deleteLines"), QStringLiteral("Delete Line")})
{
}
QVariant DeleteLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    const sptr_t total = editor->send(SCI_GETLINECOUNT);
    int s = scintillaEdit::lineStartPos(editor, startLine1);
    int e = scintillaEdit::lineEndPos(editor, endLine1);
    if (endLine1 < static_cast<int>(total))
        e = scintillaEdit::lineStartPos(editor, endLine1 + 1);
    else if (startLine1 > 1)
        s = scintillaEdit::lineEndPos(editor, startLine1 - 1);
    scintillaEdit::replaceRange(editor, s, e, QByteArray());
    setSelectionByLine(editor, qMin(startLine1, static_cast<int>(total)));
    return QVariant();
}

// ---- IndentLinesAction / OutdentLinesAction ----

IndentLinesAction::IndentLinesAction()
    : EditorAction({QStringLiteral("editor.action.indentLines"), QStringLiteral("Indent Line")})
{
}
QVariant IndentLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                const QVariantMap &)
{
    editor->send(SCI_BEGINUNDOACTION);
    editor->send(SCI_TAB);
    editor->send(SCI_ENDUNDOACTION);
    return QVariant();
}

OutdentLinesAction::OutdentLinesAction()
    : EditorAction({QStringLiteral("editor.action.outdentLines"), QStringLiteral("Outdent Line")})
{
}
QVariant OutdentLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                 const QVariantMap &)
{
    editor->send(SCI_BEGINUNDOACTION);
    editor->send(SCI_BACKTAB);
    editor->send(SCI_ENDUNDOACTION);
    return QVariant();
}

// ---- InsertLineBeforeAction / InsertLineAfterAction ----

InsertLineBeforeAction::InsertLineBeforeAction()
    : EditorAction({QStringLiteral("editor.action.insertLineBefore"), QStringLiteral("Insert Line Above")})
{
}
QVariant InsertLineBeforeAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                     const QVariantMap &)
{
    const int line1 = editor->getSelection().startLineNumber;
    const int pos = scintillaEdit::lineStartPos(editor, line1);
    scintillaEdit::replaceRange(editor, pos, pos, QByteArray("\n"));
    setSelectionByLine(editor, line1);
    return QVariant();
}

InsertLineAfterAction::InsertLineAfterAction()
    : EditorAction({QStringLiteral("editor.action.insertLineAfter"), QStringLiteral("Insert Line Below")})
{
}
QVariant InsertLineAfterAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                    const QVariantMap &)
{
    const int line1 = editor->getSelection().startLineNumber;
    const int pos = scintillaEdit::lineEndPos(editor, line1) + 1; // 越过 EOL
    scintillaEdit::replaceRange(editor, pos - 1, pos - 1, QByteArray("\n"));
    setSelectionByLine(editor, line1 + 1);
    return QVariant();
}

// ---- AbstractDeleteAllToBoundaryAction / DeleteAllLeftAction / DeleteAllRightAction ----

AbstractDeleteAllToBoundaryAction::AbstractDeleteAllToBoundaryAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant AbstractDeleteAllToBoundaryAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                                const QVariantMap &)
{
    // 对位 _getRangesToDelete：光标到行首（左）/行首到行末（右）删除。
    editor->send(SCI_DELLINELEFT);
    if (!m_left)
        editor->send(SCI_DELLINERIGHT);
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
QVariant JoinLinesAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &)
{
    int startLine1 = 0;
    int endLine1 = 0;
    selectionLinesRange(editor, startLine1, endLine1);
    if (startLine1 == endLine1)
        endLine1 += 1;
    const sptr_t total = editor->send(SCI_GETLINECOUNT);
    if (endLine1 > static_cast<int>(total))
        return QVariant();
    editor->send(SCI_SETTARGETRANGE, scintillaEdit::lineStartPos(editor, startLine1),
                 scintillaEdit::lineEndPos(editor, endLine1));
    editor->send(SCI_LINESJOIN);
    return QVariant();
}

// ---- TransposeAction ----

TransposeAction::TransposeAction()
    : EditorAction(
          {QStringLiteral("editor.action.transpose"), QStringLiteral("Transpose Characters around the Cursor")})
{
}
QVariant TransposeAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &)
{
    const int caret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    const int line1 = static_cast<int>(editor->send(SCI_LINEFROMPOSITION, caret)) + 1;
    const int lineStart = scintillaEdit::lineStartPos(editor, line1);
    if (caret <= lineStart)
        return QVariant();
    const QByteArray prev = scintillaEdit::rangeText(editor, caret - 1, caret);
    const QByteArray cur = scintillaEdit::rangeText(editor, caret, caret + 1);
    if (cur.isEmpty())
        return QVariant();
    editor->send(SCI_BEGINUNDOACTION);
    scintillaEdit::replaceRange(editor, caret - 1, caret + 1, cur + prev);
    editor->send(SCI_ENDUNDOACTION);
    editor->send(SCI_SETSEL, caret + 1, caret + 1);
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

QVariant AbstractCaseAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                 const QVariantMap &)
{
    int s = 0;
    int e = 0;
    scintillaEdit::selectionRange(editor, s, e);
    if (s == e)
    {
        s = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, s, true));
        e = static_cast<int>(editor->send(SCI_WORDENDPOSITION, s, true));
    }
    const QByteArray text = scintillaEdit::rangeText(editor, s, e);
    const QByteArray languageId = editor->languageId().toUtf8();
    const int caret = scintillaEdit::replaceRange(editor, s, e, _modifyText(text, languageId));
    editor->send(SCI_SETSEL, caret, caret);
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
