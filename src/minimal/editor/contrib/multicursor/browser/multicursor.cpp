#include "editor/contrib/multicursor/browser/multicursor.h"

#include "editor/browser/editorBrowser.h"
#include "editor/common/core/wordCharacterClassifier.h"
#include "editor/common/core/wordHelper.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

// 光标所在词的字节边界（对位 ITextModel.getWordAtPosition；承载层用 SCI 分词语义）。
QPair<int, int> wordBytesAt(editor::ITextModel *model, int offset)
{
    const core::Position caret = model->getPositionAt(offset);
    const auto word = model->getWordAtPosition(caret);
    if (!word.has_value())
        return {offset, offset};
    return {model->getOffsetAt(core::Position(caret.lineNumber, word->startColumn)),
            model->getOffsetAt(core::Position(caret.lineNumber, word->endColumn))};
}

// 对位 VSCode model.findMatches：经 ITextModel.findMatchesLineByLine 在字节区间查首个命中。
// wholeWord → SearchData.wordSeparators 非空（承载层映射 SCFIND_WHOLEWORD）；
// 命中 1 基 Range 换算回字节区间，保持调用方既有字节口径。
QPair<int, int> findMatchInRange(ICodeEditor *editor, const QByteArray &word, int from, int to, bool wholeWord,
                                 bool matchCase)
{
    if (word.isEmpty() || from > to || !editor->hasModel())
        return {-1, -1};
    const auto model = editor->getModel();
    const core::Position start = model->getPositionAt(from);
    const core::Position end = model->getPositionAt(to);
    const core::Range searchRange(start.lineNumber, start.column, end.lineNumber, end.column);
    const QString needle = QString::fromUtf8(word);
    core::WordCharacterClassifier *separators =
        wholeWord ? &core::WordClassifierCache::getMapForWordSeparators(core::USUAL_WORD_SEPARATORS) : nullptr;
    const editor::SearchData searchData(QString(), separators, needle, matchCase);
    const QList<editor::FindMatch> matches = model->findMatchesLineByLine(searchRange, searchData, false, 1);
    if (matches.isEmpty())
        return {-1, -1};
    const core::Range &hit = matches.first().range;
    return {model->getOffsetAt(hit.getStartPosition()), model->getOffsetAt(hit.getEndPosition())};
}

// 当前选区/光标所在词（对位 :740 getSearchText）：无选区取光标所在词。
QByteArray searchWord(editor::ICodeEditor *editor)
{
    int s = 0;
    int e = 0;
    s = editor->getModel()->getOffsetAt(editor->getSelection().getStartPosition());
    e = editor->getModel()->getOffsetAt(editor->getSelection().getEndPosition());
    if (s == e)
    {
        // 词边界经契约 getWordAtPosition（承载层 SCI 分词），字节换算走 getOffsetAt。
        const QPair<int, int> wordBytes = wordBytesAt(editor->getModel(), s);
        s = wordBytes.first;
        e = wordBytes.second;
    }
    if (s == e)
        return QByteArray();
    return editor->getModel()->getValue().toUtf8().mid(s, (e) - (s));
}

// 从锚点找下一处 word，命中回设选区（对位 MultiCursorSession._getNextMatch 的 findNextMatch）。
bool findAndSelect(editor::ICodeEditor *editor, const QByteArray &word, bool next, bool wholeWord, bool matchCase)
{
    if (word.isEmpty() || !editor->hasModel())
        return false;
    // 光标字节位经契约 getOffsetAt(getSelection().getPosition()) 取得（清零 SCI_GETCURRENTPOS / GETTEXTLENGTH）。
    const int anchor = editor->getModel()->getOffsetAt(editor->getSelection().getPosition());
    const int textLength = editor->getModel()->getValue().toUtf8().size();
    QPair<int, int> hit =
        findMatchInRange(editor, word, next ? anchor : 0, next ? textLength : anchor, wholeWord, matchCase);
    if (hit.first < 0)
    {
        // 回环：从文档另一半继续（对位 wrap 语义）。
        hit = findMatchInRange(editor, word, next ? 0 : anchor, next ? anchor : textLength, wholeWord, matchCase);
        if (hit.first < 0)
            return false;
    }
    // 置位走契约：命中字节区间换 1 基 Range 再设选区（清零 SCI_SETSEL / GETTARGETSTART / GETTARGETEND）。
    const core::Position begin = editor->getModel()->getPositionAt(hit.first);
    const core::Position finish = editor->getModel()->getPositionAt(hit.second);
    editor->setSelection(core::Selection::liftSelection(
        core::Selection(begin.lineNumber, begin.column, finish.lineNumber, finish.column)));
    return true;
}
} // namespace

// ---- InsertCursor* ----

InsertCursorAbove::InsertCursorAbove()
    : EditorAction({QStringLiteral("editor.action.insertCursorAbove"), QStringLiteral("Add Cursor Above")})
{
}
QVariant InsertCursorAbove::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                const QVariantMap &)
{
    // 段落上移光标收敛进载体助手（清零 SCI_PARAUP）。
    editor->paraUp();
    return QVariant();
}

InsertCursorBelow::InsertCursorBelow()
    : EditorAction({QStringLiteral("editor.action.insertCursorBelow"), QStringLiteral("Add Cursor Below")})
{
}
QVariant InsertCursorBelow::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                const QVariantMap &)
{
    // 段落下移光标收敛进载体助手（清零 SCI_PARADOWN）。
    editor->paraDown();
    return QVariant();
}

InsertCursorAtEndOfEachLineSelected::InsertCursorAtEndOfEachLineSelected()
    : EditorAction({QStringLiteral("editor.action.insertCursorAtEndOfEachLineSelected"),
                    QStringLiteral("Add Cursors to Line Ends")})
{
}
QVariant InsertCursorAtEndOfEachLineSelected::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                                  const QVariantMap &)
{
    if (!editor->hasModel())
        return QVariant();
    // 行末字节位经契约 getOffsetAt(Position(line, maxCol))，置位走 setPosition
    // （清零 SCI_GETLINEENDPOSITION / SCI_SETSEL）。
    const int line = editor->getSelection().endLineNumber;
    const int pos = editor->getModel()->getOffsetAt(core::Position(line, editor->getModel()->getLineMaxColumn(line)));
    editor->setPosition(editor->getModel()->getPositionAt(pos));
    return QVariant();
}

InsertCursorAtEndOfLineSelected::InsertCursorAtEndOfLineSelected()
    : EditorAction({QStringLiteral("editor.action.addCursorsToBottom"), QStringLiteral("Add Cursors To Bottom")})
{
}
QVariant InsertCursorAtEndOfLineSelected::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                              const QVariantMap &)
{
    if (!editor->hasModel())
        return QVariant();
    // 文末行行末经契约 getLineCount + getOffsetAt，置位走 setPosition
    // （清零 SCI_GETLINECOUNT / SCI_GETLINEENDPOSITION / SCI_SETSEL）。
    const int line = editor->getModel()->getLineCount();
    const int pos = editor->getModel()->getOffsetAt(core::Position(line, editor->getModel()->getLineMaxColumn(line)));
    editor->setPosition(editor->getModel()->getPositionAt(pos));
    return QVariant();
}

InsertCursorAtTopOfLineSelected::InsertCursorAtTopOfLineSelected()
    : EditorAction({QStringLiteral("editor.action.addCursorsToTop"), QStringLiteral("Add Cursors To Top")})
{
}
QVariant InsertCursorAtTopOfLineSelected::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                              const QVariantMap &)
{
    if (!editor->hasModel())
        return QVariant();
    // 文首字节位经契约 getOffsetAt(Position(1,1))，置位走 setPosition
    // （清零 SCI_POSITIONFROMLINE / SCI_SETSEL）。
    const core::Position top(1, 1);
    editor->setPosition(top);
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

MultiCursorSessionResult MultiCursorSession::addSelectionToNext(editor::ICodeEditor *editor) const
{
    const QByteArray word = searchText.isEmpty() ? searchWord(editor) : searchText;
    findAndSelect(editor, word, true, wholeWord, matchCase);
    const core::Selection sel = editor->getSelection();
    return MultiCursorSessionResult(
        {sel}, core::Range(sel.startLineNumber, sel.startColumn, sel.endLineNumber, sel.endColumn), ScrollType::Smooth);
}

MultiCursorSessionResult MultiCursorSession::addSelectionToPrevious(editor::ICodeEditor *editor) const
{
    const QByteArray word = searchText.isEmpty() ? searchWord(editor) : searchText;
    findAndSelect(editor, word, false, wholeWord, matchCase);
    const core::Selection sel = editor->getSelection();
    return MultiCursorSessionResult(
        {sel}, core::Range(sel.startLineNumber, sel.startColumn, sel.endLineNumber, sel.endColumn), ScrollType::Smooth);
}

// ---- MultiCursorSelectionController ----

MultiCursorSelectionController::MultiCursorSelectionController(editor::ICodeEditor *editor) : m_editor(editor) {}

QList<core::Range> MultiCursorSelectionController::selectAll(const QByteArray &searchText, bool wholeWord,
                                                             bool matchCase)
{
    QList<core::Range> ranges;
    if (searchText.isEmpty() || !m_editor || !m_editor->hasModel())
        return ranges;
    // 对位基准 model.findMatches：逐处搜索经载体助手，命中字节区间换 1 基 Range 走契约 getPositionAt
    // （清零 SETSEARCHFLAGS/SETTARGETSTART/SETTARGETEND/SEARCHINTARGET/GETTARGETSTART/GETTARGETEND/
    // LINEFROMPOSITION/POSITIONFROMLINE/GETTEXTLENGTH）。
    const int textLength = m_editor->getModel()->getValue().toUtf8().size();
    int pos = 0;
    while (pos <= textLength)
    {
        const QPair<int, int> hit = findMatchInRange(m_editor, searchText, pos, textLength, wholeWord, matchCase);
        if (hit.first < 0)
            break;
        const core::Position start = m_editor->getModel()->getPositionAt(hit.first);
        const core::Position end = m_editor->getModel()->getPositionAt(hit.second);
        ranges.append(core::Range(start.lineNumber, start.column, end.lineNumber, end.column));
        pos = hit.second > pos ? hit.second : pos + 1;
    }
    return ranges;
}

// ---- MultiCursorSelectionControllerAction 族 ----

MultiCursorSelectionControllerAction::MultiCursorSelectionControllerAction(const IActionOptions &opts)
    : EditorAction(opts)
{
}
QVariant MultiCursorSelectionControllerAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                                   const QVariantMap &)
{
    return _run(editor);
}

AddSelectionToNextFindMatchAction::AddSelectionToNextFindMatchAction()
    : MultiCursorSelectionControllerAction({QStringLiteral("editor.action.addSelectionToNextFindMatch"),
                                            QStringLiteral("Add Selection To Next Find Match")})
{
}
QVariant AddSelectionToNextFindMatchAction::_run(editor::ICodeEditor *editor)
{
    findAndSelect(editor, searchWord(editor), true, false, false);
    return QVariant();
}

AddSelectionToPreviousFindMatchAction::AddSelectionToPreviousFindMatchAction()
    : MultiCursorSelectionControllerAction({QStringLiteral("editor.action.addSelectionToPreviousFindMatch"),
                                            QStringLiteral("Add Selection To Previous Find Match")})
{
}
QVariant AddSelectionToPreviousFindMatchAction::_run(editor::ICodeEditor *editor)
{
    findAndSelect(editor, searchWord(editor), false, false, false);
    return QVariant();
}

MoveSelectionToNextFindMatchAction::MoveSelectionToNextFindMatchAction()
    : MultiCursorSelectionControllerAction({QStringLiteral("editor.action.moveSelectionToNextFindMatch"),
                                            QStringLiteral("Move Selection To Next Find Match")})
{
}
QVariant MoveSelectionToNextFindMatchAction::_run(editor::ICodeEditor *editor)
{
    findAndSelect(editor, searchWord(editor), true, false, false);
    return QVariant();
}

MoveSelectionToPreviousFindMatchAction::MoveSelectionToPreviousFindMatchAction()
    : MultiCursorSelectionControllerAction({QStringLiteral("editor.action.moveSelectionToPreviousFindMatch"),
                                            QStringLiteral("Move Selection To Previous Find Match")})
{
}
QVariant MoveSelectionToPreviousFindMatchAction::_run(editor::ICodeEditor *editor)
{
    findAndSelect(editor, searchWord(editor), false, false, false);
    return QVariant();
}

SelectHighlightsAction::SelectHighlightsAction()
    : MultiCursorSelectionControllerAction(
          {QStringLiteral("editor.action.selectHighlights"), QStringLiteral("Select All Occurrences of Find Match")})
{
}
QVariant SelectHighlightsAction::_run(editor::ICodeEditor *editor)
{
    const QByteArray word = searchWord(editor);
    if (word.isEmpty() || !editor->hasModel())
        return QVariant();
    // 全词首处匹配经载体助手，命中置位走契约（清零 SETSEARCHFLAGS/SETTARGET*/SEARCHINTARGET/SETSEL）。
    const int textLength = editor->getModel()->getValue().toUtf8().size();
    const QPair<int, int> hit = findMatchInRange(editor, word, 0, textLength, true, false);
    if (hit.first >= 0)
    {
        const core::Position start = editor->getModel()->getPositionAt(hit.first);
        const core::Position end = editor->getModel()->getPositionAt(hit.second);
        editor->setSelection(core::Selection::liftSelection(
            core::Selection(start.lineNumber, start.column, end.lineNumber, end.column)));
    }
    return QVariant();
}

CompatChangeAll::CompatChangeAll()
    : MultiCursorSelectionControllerAction(
          {QStringLiteral("editor.action.changeAll"), QStringLiteral("Change All Occurrences")})
{
}
QVariant CompatChangeAll::_run(editor::ICodeEditor *editor)
{
    const QByteArray word = searchWord(editor);
    if (word.isEmpty() || !editor->hasModel())
        return QVariant();
    // 全词首处匹配经载体助手，命中置位走契约（清零 SETSEARCHFLAGS/SETTARGET*/SEARCHINTARGET/SETSEL）。
    const int textLength = editor->getModel()->getValue().toUtf8().size();
    const QPair<int, int> hit = findMatchInRange(editor, word, 0, textLength, true, false);
    if (hit.first >= 0)
    {
        const core::Position start = editor->getModel()->getPositionAt(hit.first);
        const core::Position end = editor->getModel()->getPositionAt(hit.second);
        editor->setSelection(core::Selection::liftSelection(
            core::Selection(start.lineNumber, start.column, end.lineNumber, end.column)));
    }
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

SelectionHighlighter::SelectionHighlighter(editor::ICodeEditor *editor) : m_editor(editor) {}

void SelectionHighlighter::highlight(const QByteArray &searchText, bool wholeWord, bool matchCase)
{
    // 对位 :890 highlight：计算并缓存匹配集合（SCI_SEARCHINTARGET 承载 findMatches）。
    QList<core::Range> matches;
    if (m_editor && !searchText.isEmpty())
    {
        MultiCursorSelectionController controller(m_editor);
        matches = controller.selectAll(searchText, wholeWord, matchCase);
    }
    // 数据代际版本号走契约 getVersionId（清零 SCI_GETTEXTLENGTH）。
    const int version = m_editor && m_editor->hasModel() ? m_editor->getModel()->getVersionId() : 0;
    m_state = SelectionHighlighterState(version, searchText, matchCase, matches);
}

void SelectionHighlighter::clear() { m_state.reset(); }

// ---- FocusCursor 族 ----

FocusNextCursor::FocusNextCursor()
    : EditorAction({QStringLiteral("editor.action.focusNextCursor"), QStringLiteral("Focus Next Cursor")})
{
}
QVariant FocusNextCursor::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &)
{
    // 单区间降级：光标前进一个词位（对应多光标序列的下一个），收敛进载体助手（清零 SCI_WORDRIGHT）。
    editor->wordRight();
    return QVariant();
}

FocusPreviousCursor::FocusPreviousCursor()
    : EditorAction({QStringLiteral("editor.action.focusPreviousCursor"), QStringLiteral("Focus Previous Cursor")})
{
}
QVariant FocusPreviousCursor::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                  const QVariantMap &)
{
    // 单区间降级收敛进载体助手（清零 SCI_WORDLEFT）。
    editor->wordLeft();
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
