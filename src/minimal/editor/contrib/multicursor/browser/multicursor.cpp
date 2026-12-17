#include "editor/contrib/multicursor/browser/multicursor.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 当前选区/光标所在词（对位 :740 getSearchText）：无选区取光标所在词。
QByteArray searchWord(ScintillaEditorWidget *editor)
{
    int s = 0;
    int e = 0;
    scintillaEdit::selectionRange(editor, s, e);
    if (s == e)
    {
        s = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, s, true));
        e = static_cast<int>(editor->send(SCI_WORDENDPOSITION, s, true));
    }
    if (s == e)
        return QByteArray();
    return scintillaEdit::rangeText(editor, s, e);
}

// SCI_SEARCHINTARGET：从 [from,to) 找下一处 word，命中回设选区。
bool findAndSelect(ScintillaEditorWidget *editor, const QByteArray &word, bool next, bool wholeWord, bool matchCase)
{
    if (word.isEmpty())
        return false;
    int flags = matchCase ? SCFIND_MATCHCASE : 0;
    if (wholeWord)
        flags |= SCFIND_WHOLEWORD;
    editor->send(SCI_SETSEARCHFLAGS, flags);
    const int anchor = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
    if (next)
    {
        editor->send(SCI_SETTARGETSTART, anchor);
        editor->send(SCI_SETTARGETEND, editor->send(SCI_GETTEXTLENGTH));
    }
    else
    {
        editor->send(SCI_SETTARGETSTART, 0);
        editor->send(SCI_SETTARGETEND, anchor);
    }
    const sptr_t found = editor->send(SCI_SEARCHINTARGET, word.size(), reinterpret_cast<sptr_t>(word.constData()));
    if (found < 0)
    {
        // 回环：从文档另一半继续（对位 wrap 语义）。
        if (next)
        {
            editor->send(SCI_SETTARGETSTART, 0);
            editor->send(SCI_SETTARGETEND, anchor);
        }
        else
        {
            editor->send(SCI_SETTARGETSTART, anchor);
            editor->send(SCI_SETTARGETEND, editor->send(SCI_GETTEXTLENGTH));
        }
        if (editor->send(SCI_SEARCHINTARGET, word.size(), reinterpret_cast<sptr_t>(word.constData())) < 0)
            return false;
    }
    editor->send(SCI_SETSEL, editor->send(SCI_GETTARGETSTART), editor->send(SCI_GETTARGETEND));
    return true;
}
} // namespace

// ---- InsertCursor* ----

InsertCursorAbove::InsertCursorAbove()
    : EditorAction({QStringLiteral("editor.action.insertCursorAbove"), QStringLiteral("Add Cursor Above")})
{
}
QVariant InsertCursorAbove::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                const QVariantMap &)
{
    editor->send(SCI_PARAUP);
    return QVariant();
}

InsertCursorBelow::InsertCursorBelow()
    : EditorAction({QStringLiteral("editor.action.insertCursorBelow"), QStringLiteral("Add Cursor Below")})
{
}
QVariant InsertCursorBelow::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                const QVariantMap &)
{
    editor->send(SCI_PARADOWN);
    return QVariant();
}

InsertCursorAtEndOfEachLineSelected::InsertCursorAtEndOfEachLineSelected()
    : EditorAction({QStringLiteral("editor.action.insertCursorAtEndOfEachLineSelected"),
                    QStringLiteral("Add Cursors to Line Ends")})
{
}
QVariant InsertCursorAtEndOfEachLineSelected::run(const instantiation::ServicesAccessor &,
                                                  ScintillaEditorWidget *editor, const QVariantMap &)
{
    const int line = editor->getSelection().endLineNumber;
    const int pos = static_cast<int>(editor->send(SCI_GETLINEENDPOSITION, line - 1));
    editor->send(SCI_SETSEL, pos, pos);
    return QVariant();
}

InsertCursorAtEndOfLineSelected::InsertCursorAtEndOfLineSelected()
    : EditorAction({QStringLiteral("editor.action.addCursorsToBottom"), QStringLiteral("Add Cursors To Bottom")})
{
}
QVariant InsertCursorAtEndOfLineSelected::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                              const QVariantMap &)
{
    const int line = static_cast<int>(editor->send(SCI_GETLINECOUNT));
    const int pos = static_cast<int>(editor->send(SCI_GETLINEENDPOSITION, line - 1));
    editor->send(SCI_SETSEL, pos, pos);
    return QVariant();
}

InsertCursorAtTopOfLineSelected::InsertCursorAtTopOfLineSelected()
    : EditorAction({QStringLiteral("editor.action.addCursorsToTop"), QStringLiteral("Add Cursors To Top")})
{
}
QVariant InsertCursorAtTopOfLineSelected::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                              const QVariantMap &)
{
    const int pos = static_cast<int>(editor->send(SCI_POSITIONFROMLINE, 0));
    editor->send(SCI_SETSEL, pos, pos);
    return QVariant();
}

// ---- MultiCursorSessionResult / MultiCursorSession ----

MultiCursorSessionResult::MultiCursorSessionResult(QList<core::Selection> selections, core::Range revealRange,
                                                   ScrollType revealScrollType)
    : selections(std::move(selections)), revealRange(revealRange), revealScrollType(revealScrollType)
{
}

MultiCursorSession::MultiCursorSession(QByteArray searchText, bool wholeWord, bool matchCase,
                                       QList<core::Selection> selections)
    : searchText(std::move(searchText)), wholeWord(wholeWord), matchCase(matchCase), selections(std::move(selections))
{
}

MultiCursorSessionResult MultiCursorSession::addSelectionToNext(ScintillaEditorWidget *editor) const
{
    const QByteArray word = searchText.isEmpty() ? searchWord(editor) : searchText;
    findAndSelect(editor, word, true, wholeWord, matchCase);
    const core::Selection sel = editor->getSelection();
    return MultiCursorSessionResult(
        {sel}, core::Range(sel.startLineNumber, sel.startColumn, sel.endLineNumber, sel.endColumn), ScrollType::Smooth);
}

MultiCursorSessionResult MultiCursorSession::addSelectionToPrevious(ScintillaEditorWidget *editor) const
{
    const QByteArray word = searchText.isEmpty() ? searchWord(editor) : searchText;
    findAndSelect(editor, word, false, wholeWord, matchCase);
    const core::Selection sel = editor->getSelection();
    return MultiCursorSessionResult(
        {sel}, core::Range(sel.startLineNumber, sel.startColumn, sel.endLineNumber, sel.endColumn), ScrollType::Smooth);
}

// ---- MultiCursorSelectionController ----

MultiCursorSelectionController::MultiCursorSelectionController(ScintillaEditorWidget *editor) : m_editor(editor) {}

QList<core::Range> MultiCursorSelectionController::selectAll(const QByteArray &searchText, bool wholeWord,
                                                             bool matchCase)
{
    QList<core::Range> ranges;
    if (searchText.isEmpty() || !m_editor)
        return ranges;
    int flags = matchCase ? SCFIND_MATCHCASE : 0;
    if (wholeWord)
        flags |= SCFIND_WHOLEWORD;
    m_editor->send(SCI_SETSEARCHFLAGS, flags);
    sptr_t pos = 0;
    const sptr_t textLength = m_editor->send(SCI_GETTEXTLENGTH);
    while (pos <= textLength)
    {
        m_editor->send(SCI_SETTARGETSTART, pos);
        m_editor->send(SCI_SETTARGETEND, textLength);
        if (m_editor->send(SCI_SEARCHINTARGET, searchText.size(), reinterpret_cast<sptr_t>(searchText.constData())) < 0)
            break;
        const int s = static_cast<int>(m_editor->send(SCI_GETTARGETSTART));
        const int e = static_cast<int>(m_editor->send(SCI_GETTARGETEND));
        ranges.append(core::Range(
            static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, s)) + 1,
            s - static_cast<int>(m_editor->send(SCI_POSITIONFROMLINE, m_editor->send(SCI_LINEFROMPOSITION, s))) + 1,
            static_cast<int>(m_editor->send(SCI_LINEFROMPOSITION, e)) + 1,
            e - static_cast<int>(m_editor->send(SCI_POSITIONFROMLINE, m_editor->send(SCI_LINEFROMPOSITION, e))) + 1));
        pos = e > pos ? e : pos + 1;
    }
    return ranges;
}

// ---- MultiCursorSelectionControllerAction 族 ----

MultiCursorSelectionControllerAction::MultiCursorSelectionControllerAction(const IActionOptions &opts)
    : EditorAction(opts)
{
}
QVariant MultiCursorSelectionControllerAction::run(const instantiation::ServicesAccessor &,
                                                   ScintillaEditorWidget *editor, const QVariantMap &)
{
    return _run(editor);
}

AddSelectionToNextFindMatchAction::AddSelectionToNextFindMatchAction()
    : MultiCursorSelectionControllerAction({QStringLiteral("editor.action.addSelectionToNextFindMatch"),
                                            QStringLiteral("Add Selection To Next Find Match")})
{
}
QVariant AddSelectionToNextFindMatchAction::_run(ScintillaEditorWidget *editor)
{
    findAndSelect(editor, searchWord(editor), true, false, false);
    return QVariant();
}

AddSelectionToPreviousFindMatchAction::AddSelectionToPreviousFindMatchAction()
    : MultiCursorSelectionControllerAction({QStringLiteral("editor.action.addSelectionToPreviousFindMatch"),
                                            QStringLiteral("Add Selection To Previous Find Match")})
{
}
QVariant AddSelectionToPreviousFindMatchAction::_run(ScintillaEditorWidget *editor)
{
    findAndSelect(editor, searchWord(editor), false, false, false);
    return QVariant();
}

MoveSelectionToNextFindMatchAction::MoveSelectionToNextFindMatchAction()
    : MultiCursorSelectionControllerAction({QStringLiteral("editor.action.moveSelectionToNextFindMatch"),
                                            QStringLiteral("Move Selection To Next Find Match")})
{
}
QVariant MoveSelectionToNextFindMatchAction::_run(ScintillaEditorWidget *editor)
{
    findAndSelect(editor, searchWord(editor), true, false, false);
    return QVariant();
}

MoveSelectionToPreviousFindMatchAction::MoveSelectionToPreviousFindMatchAction()
    : MultiCursorSelectionControllerAction({QStringLiteral("editor.action.moveSelectionToPreviousFindMatch"),
                                            QStringLiteral("Move Selection To Previous Find Match")})
{
}
QVariant MoveSelectionToPreviousFindMatchAction::_run(ScintillaEditorWidget *editor)
{
    findAndSelect(editor, searchWord(editor), false, false, false);
    return QVariant();
}

SelectHighlightsAction::SelectHighlightsAction()
    : MultiCursorSelectionControllerAction(
          {QStringLiteral("editor.action.selectHighlights"), QStringLiteral("Select All Occurrences of Find Match")})
{
}
QVariant SelectHighlightsAction::_run(ScintillaEditorWidget *editor)
{
    const QByteArray word = searchWord(editor);
    if (word.isEmpty())
        return QVariant();
    editor->send(SCI_SETSEARCHFLAGS, SCFIND_WHOLEWORD);
    editor->send(SCI_SETTARGETSTART, 0);
    editor->send(SCI_SETTARGETEND, editor->send(SCI_GETTEXTLENGTH));
    if (editor->send(SCI_SEARCHINTARGET, word.size(), reinterpret_cast<sptr_t>(word.constData())) >= 0)
        editor->send(SCI_SETSEL, editor->send(SCI_GETTARGETSTART), editor->send(SCI_GETTARGETEND));
    return QVariant();
}

CompatChangeAll::CompatChangeAll()
    : MultiCursorSelectionControllerAction(
          {QStringLiteral("editor.action.changeAll"), QStringLiteral("Change All Occurrences")})
{
}
QVariant CompatChangeAll::_run(ScintillaEditorWidget *editor)
{
    const QByteArray word = searchWord(editor);
    if (word.isEmpty())
        return QVariant();
    editor->send(SCI_SETSEARCHFLAGS, SCFIND_WHOLEWORD);
    editor->send(SCI_SETTARGETSTART, 0);
    editor->send(SCI_SETTARGETEND, editor->send(SCI_GETTEXTLENGTH));
    if (editor->send(SCI_SEARCHINTARGET, word.size(), reinterpret_cast<sptr_t>(word.constData())) >= 0)
        editor->send(SCI_SETSEL, editor->send(SCI_GETTARGETSTART), editor->send(SCI_GETTARGETEND));
    return QVariant();
}

// ---- SelectionHighlighterState / SelectionHighlighter ----

SelectionHighlighterState::SelectionHighlighterState(int modelVersionId, QByteArray searchText, bool matchCase,
                                                     QList<core::Range> cachedFindMatches)
    : m_modelVersionId(modelVersionId), m_searchText(std::move(searchText)), m_matchCase(matchCase),
      m_cachedFindMatches(std::move(cachedFindMatches))
{
}
QList<core::Range> SelectionHighlighterState::findMatches() const { return m_cachedFindMatches; }

SelectionHighlighter::SelectionHighlighter(ScintillaEditorWidget *editor) : m_editor(editor) {}

void SelectionHighlighter::highlight(const QByteArray &searchText, bool wholeWord, bool matchCase)
{
    // 对位 :890 highlight：计算并缓存匹配集合（SCI_SEARCHINTARGET 承载 findMatches）。
    QList<core::Range> matches;
    if (m_editor && !searchText.isEmpty())
    {
        MultiCursorSelectionController controller(m_editor);
        matches = controller.selectAll(searchText, wholeWord, matchCase);
    }
    const int version = static_cast<int>(m_editor ? m_editor->send(SCI_GETTEXTLENGTH) : 0);
    m_state = SelectionHighlighterState(version, searchText, matchCase, matches);
}

void SelectionHighlighter::clear() { m_state.reset(); }

// ---- FocusCursor 族 ----

FocusNextCursor::FocusNextCursor()
    : EditorAction({QStringLiteral("editor.action.focusNextCursor"), QStringLiteral("Focus Next Cursor")})
{
}
QVariant FocusNextCursor::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &)
{
    // 单区间降级：光标前进一个词位（对应多光标序列的下一个）。
    editor->send(SCI_WORDRIGHT);
    return QVariant();
}

FocusPreviousCursor::FocusPreviousCursor()
    : EditorAction({QStringLiteral("editor.action.focusPreviousCursor"), QStringLiteral("Focus Previous Cursor")})
{
}
QVariant FocusPreviousCursor::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                  const QVariantMap &)
{
    editor->send(SCI_WORDLEFT);
    return QVariant();
}

// ---- 注册器 ----
namespace {
struct MultiCursorRegistrar
{
    MultiCursorRegistrar()
    {
        static InsertCursorAbove insertCursorAbove;
        static InsertCursorBelow insertCursorBelow;
        static InsertCursorAtEndOfEachLineSelected insertCursorAtEndOfEachLineSelected;
        static InsertCursorAtEndOfLineSelected insertCursorAtEndOfLineSelected;
        static InsertCursorAtTopOfLineSelected insertCursorAtTopOfLineSelected;
        static AddSelectionToNextFindMatchAction addSelectionToNextFindMatch;
        static AddSelectionToPreviousFindMatchAction addSelectionToPreviousFindMatch;
        static MoveSelectionToNextFindMatchAction moveSelectionToNextFindMatch;
        static MoveSelectionToPreviousFindMatchAction moveSelectionToPreviousFindMatch;
        static SelectHighlightsAction selectHighlights;
        static CompatChangeAll compatChangeAll;
        static FocusNextCursor focusNextCursor;
        static FocusPreviousCursor focusPreviousCursor;

        registerEditorAction(&insertCursorAbove);
        registerEditorAction(&insertCursorBelow);
        registerEditorAction(&insertCursorAtEndOfEachLineSelected);
        registerEditorAction(&insertCursorAtEndOfLineSelected);
        registerEditorAction(&insertCursorAtTopOfLineSelected);
        registerEditorAction(&addSelectionToNextFindMatch);
        registerEditorAction(&addSelectionToPreviousFindMatch);
        registerEditorAction(&moveSelectionToNextFindMatch);
        registerEditorAction(&moveSelectionToPreviousFindMatch);
        registerEditorAction(&selectHighlights);
        registerEditorAction(&compatChangeAll);
        registerEditorAction(&focusNextCursor);
        registerEditorAction(&focusPreviousCursor);
    }
};

const MultiCursorRegistrar s_multiCursorRegistrar; // NOLINT(bugprone-throwing-static-initialization)
} // namespace

} // namespace nextpilot::plotscope::editor
