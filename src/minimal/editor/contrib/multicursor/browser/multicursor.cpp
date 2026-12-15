#include "editor/contrib/multicursor/browser/multicursor.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 光标行移动（insertCursorAbove/Below 的单区间降级，头注登记）。
class InsertCursorVerticalAction final : public EditorAction
{
public:
    InsertCursorVerticalAction(bool up)
        : EditorAction({up ? QStringLiteral("editor.action.insertCursorAbove")
                           : QStringLiteral("editor.action.insertCursorBelow"),
                        up ? QStringLiteral("Add Cursor Above") : QStringLiteral("Add Cursor Below")}),
          m_up(up)
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 单区间降级：光标上/下移一行，列保持（多光标展开退化为移动）。
        editor->send(m_up ? SCI_PARAUP : SCI_PARADOWN);
        return QVariant();
    }

private:
    bool m_up;
};

// 选区行端点光标（insertCursorAtEndOfEachLineSelected/addCursorsToBottom/ToTop 降级）。
class InsertCursorLineEndAction final : public EditorAction
{
public:
    enum Mode
    {
        EachLine, // 'editor.action.insertCursorAtEndOfEachLineSelected'
        Bottom,   // 'editor.action.addCursorsToBottom'
        Top       // 'editor.action.addCursorsToTop'
    };
    InsertCursorLineEndAction(Mode mode) : EditorAction({idFor(mode), labelFor(mode)}), m_mode(mode) {}
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 单区间降级：光标落选区行末（EachLine/Bottom）或行首（Top）。
        const core::Selection sel = editor->getSelection();
        const int line = m_mode == Top ? sel.startLineNumber : sel.endLineNumber;
        const int pos =
            m_mode == Top ? scintillaEdit::lineStartPos(editor, line) : scintillaEdit::lineEndPos(editor, line);
        editor->send(SCI_SETSEL, pos, pos);
        return QVariant();
    }

private:
    static QString idFor(Mode mode)
    {
        switch (mode)
        {
            case EachLine: return QStringLiteral("editor.action.insertCursorAtEndOfEachLineSelected");
            case Bottom: return QStringLiteral("editor.action.addCursorsToBottom");
            case Top: return QStringLiteral("editor.action.addCursorsToTop");
        }
        return QString();
    }
    static QString labelFor(Mode mode)
    {
        switch (mode)
        {
            case EachLine: return QStringLiteral("Add Cursors to Line Ends");
            case Bottom: return QStringLiteral("Add Cursors To Bottom");
            case Top: return QStringLiteral("Add Cursors To Top");
        }
        return QString();
    }
    Mode m_mode;
};

// addSelectionToNextFindMatch/Previous（:726/:750）+ move 变体（:769/:787）：
// SCI 查找的下一/上一匹配扩展选区（单区间降级，头注登记）。
class FindMatchSelectionAction final : public EditorAction
{
public:
    FindMatchSelectionAction(bool next, bool move) : EditorAction({idFor(next, move), labelFor(next)}), m_next(next) {}
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 当前选区文本为查找词（基准 :740 getSearchText）；无选区取光标所在词。
        int s = 0;
        int e = 0;
        scintillaEdit::selectionRange(editor, s, e);
        if (s == e)
        {
            s = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, s, true));
            e = static_cast<int>(editor->send(SCI_WORDENDPOSITION, s, true));
        }
        if (s == e)
            return QVariant();
        const QByteArray word = scintillaEdit::rangeText(editor, s, e);
        editor->send(SCI_SETSEARCHFLAGS, SCFIND_WHOLEWORD | SCFIND_MATCHCASE);
        editor->send(SCI_SETTARGETSTART, m_next ? e : s - 1);
        editor->send(SCI_SETTARGETEND, m_next ? editor->send(SCI_GETTEXTLENGTH) : 0);
        const sptr_t found = editor->send(SCI_SEARCHINTARGET, word.size(), reinterpret_cast<sptr_t>(word.constData()));
        if (found >= 0)
        {
            const int fs = static_cast<int>(editor->send(SCI_GETTARGETSTART));
            const int fe = static_cast<int>(editor->send(SCI_GETTARGETEND));
            editor->send(SCI_SETSEL, fs, fe);
        }
        return QVariant();
    }

private:
    static QString idFor(bool next, bool move)
    {
        if (next)
            return move ? QStringLiteral("editor.action.moveSelectionToNextFindMatch")
                        : QStringLiteral("editor.action.addSelectionToNextFindMatch");
        return move ? QStringLiteral("editor.action.moveSelectionToPreviousFindMatch")
                    : QStringLiteral("editor.action.addSelectionToPreviousFindMatch");
    }
    static QString labelFor(bool next)
    {
        return next ? QStringLiteral("Add Selection To Next Find Match")
                    : QStringLiteral("Add Selection To Previous Find Match");
    }
    bool m_next;
};

// selectHighlights（:817 附近）/ changeAll：全文档选中当前词（单区间 = 唯一词选区）。
class SelectHighlightsAction final : public EditorAction
{
public:
    SelectHighlightsAction(bool highlights)
        : EditorAction({highlights ? QStringLiteral("editor.action.selectHighlights")
                                   : QStringLiteral("editor.action.changeAll"),
                        highlights ? QStringLiteral("Select All Occurrences of Find Match")
                                   : QStringLiteral("Change All Occurrences")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 单区间降级（头注）：选中最前一处出现（多选区不承载）。
        int s = 0;
        int e = 0;
        scintillaEdit::selectionRange(editor, s, e);
        if (s == e)
        {
            s = static_cast<int>(editor->send(SCI_WORDSTARTPOSITION, s, true));
            e = static_cast<int>(editor->send(SCI_WORDENDPOSITION, s, true));
        }
        if (s == e)
            return QVariant();
        const QByteArray word = scintillaEdit::rangeText(editor, s, e);
        editor->send(SCI_SETSEARCHFLAGS, SCFIND_WHOLEWORD);
        editor->send(SCI_SETTARGETSTART, 0);
        editor->send(SCI_SETTARGETEND, editor->send(SCI_GETTEXTLENGTH));
        const sptr_t found = editor->send(SCI_SEARCHINTARGET, word.size(), reinterpret_cast<sptr_t>(word.constData()));
        if (found >= 0)
            editor->send(SCI_SETSEL, editor->send(SCI_GETTARGETSTART), editor->send(SCI_GETTARGETEND));
        return QVariant();
    }
};

struct MultiCursorRegistrar
{
    MultiCursorRegistrar()
    {
        static InsertCursorVerticalAction insertCursorAbove(true);
        static InsertCursorVerticalAction insertCursorBelow(false);
        static InsertCursorLineEndAction eachLine(InsertCursorLineEndAction::EachLine);
        static InsertCursorLineEndAction bottom(InsertCursorLineEndAction::Bottom);
        static InsertCursorLineEndAction top(InsertCursorLineEndAction::Top);
        static FindMatchSelectionAction addNext(true, false);
        static FindMatchSelectionAction addPrev(false, false);
        static FindMatchSelectionAction moveNext(true, true);
        static FindMatchSelectionAction movePrev(false, true);
        static SelectHighlightsAction selectHighlights(true);
        static SelectHighlightsAction changeAll(false);

        registerEditorAction(&insertCursorAbove);
        registerEditorAction(&insertCursorBelow);
        registerEditorAction(&eachLine);
        registerEditorAction(&bottom);
        registerEditorAction(&top);
        registerEditorAction(&addNext);
        registerEditorAction(&addPrev);
        registerEditorAction(&moveNext);
        registerEditorAction(&movePrev);
        registerEditorAction(&selectHighlights);
        registerEditorAction(&changeAll);
    }
};

const MultiCursorRegistrar s_multiCursorRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
