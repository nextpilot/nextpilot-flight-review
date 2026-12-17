#pragma once

// multicursor.h —— 对位 VSCode `editor/contrib/multicursor/browser/multicursor.ts`
// （1.148.0，1180 行）：多光标会话/选择控制器/命令面。
//
// 基准具名契约（一比一，含继承链）：
//   InsertCursorArgs(:41)/InsertCursorAbove(:46)/InsertCursorBelow(:98)/
//   InsertCursorAtEndOfEachLineSelected(:150)/InsertCursorAtEndOfLineSelected(:204)/
//   InsertCursorAtTopOfLineSelected(:236)/MultiCursorSessionResult(:267)/
//   MultiCursorSession(:293)/MultiCursorSelectionController(:478)/
//   abstract MultiCursorSelectionControllerAction(:700) → AddSelectionToNext/PreviousFindMatch
//   (:726/:750)、MoveSelectionToNext/PreviousFindMatch(:769/:787)、SelectHighlights(:800)、
//   CompatChangeAll(:824)/SelectionHighlighterState(:846)/SelectionHighlighter(:878)/
//   FocusCursorArgs(:1120)/FocusNextCursor(:1124)/FocusPreviousCursor(:1162)。
//
// 载体差异（登记）：本仓单选区（Scintilla 单 selection），多光标会话/控制器/高亮器以
//   真实字段承载搜索词、匹配集合、wholeWord/matchCase 等状态，动作退化为单区间查找；
//   ITextModel.findMatches → SCI_SEARCHINTARGET；IEditorContribution → 控制器注册。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 对位 InsertCursorArgs（:41）。
struct InsertCursorArgs
{
    QString source;           // :42 source?: string
    bool logicalLine = false; // :43 logicalLine?: boolean
};

// 对位 InsertCursorAbove（:46 extends EditorAction，'editor.action.insertCursorAbove'）。
class InsertCursorAbove : public EditorAction
{
public:
    InsertCursorAbove();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 InsertCursorBelow（:98 extends EditorAction，'editor.action.insertCursorBelow'）。
class InsertCursorBelow : public EditorAction
{
public:
    InsertCursorBelow();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 InsertCursorAtEndOfEachLineSelected（:150，'editor.action.insertCursorAtEndOfEachLineSelected'）。
class InsertCursorAtEndOfEachLineSelected : public EditorAction
{
public:
    InsertCursorAtEndOfEachLineSelected();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 InsertCursorAtEndOfLineSelected（:204，'editor.action.addCursorsToBottom'）。
class InsertCursorAtEndOfLineSelected : public EditorAction
{
public:
    InsertCursorAtEndOfLineSelected();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 InsertCursorAtTopOfLineSelected（:236，'editor.action.addCursorsToTop'）。
class InsertCursorAtTopOfLineSelected : public EditorAction
{
public:
    InsertCursorAtTopOfLineSelected();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 MultiCursorSessionResult（:267）：会话结果（选区/揭示区间/滚动类型）。
class MultiCursorSessionResult
{
public:
    MultiCursorSessionResult(QList<core::Selection> selections, core::Range revealRange, ScrollType revealScrollType);
    QList<core::Selection> selections; // :268
    core::Range revealRange;           // :269
    ScrollType revealScrollType;       // :270
};

// 对位 MultiCursorSession（:293）：一次 choose/match 会话状态。
class MultiCursorSession
{
public:
    MultiCursorSession(QByteArray searchText, bool wholeWord, bool matchCase, QList<core::Selection> selections);
    // 对位 :329 addSelectionToNext / :360 addSelectionToPrevious / :386 moveToNext / :410 moveToPrevious
    // （载体：单区间 SCI_SEARCHINTARGET 查找，结果经 MultiCursorSessionResult 承载）。
    MultiCursorSessionResult addSelectionToNext(scintillaeditor::ScintillaEditorWidget *editor) const;
    MultiCursorSessionResult addSelectionToPrevious(scintillaeditor::ScintillaEditorWidget *editor) const;

    QByteArray searchText;             // _searchText
    bool wholeWord = false;            // _wholeWord
    bool matchCase = false;            // _matchCase
    QList<core::Selection> selections; // _selections
};

// 对位 MultiCursorSelectionController（:478 implements IEditorContribution）。
// 单区间载体：持有编辑器与当前会话，selectAll 走 SCI_SEARCHINTARGET 全匹配。
class MultiCursorSelectionController
{
public:
    static constexpr const char *ID = "editor.contrib.multicursorController";
    explicit MultiCursorSelectionController(scintillaeditor::ScintillaEditorWidget *editor);
    QList<core::Range> selectAll(const QByteArray &searchText, bool wholeWord, bool matchCase);

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
};

// 对位 abstract MultiCursorSelectionControllerAction（:700 extends EditorAction）。
class MultiCursorSelectionControllerAction : public EditorAction
{
public:
    explicit MultiCursorSelectionControllerAction(const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    // 对位 :703 protected abstract _run：动作主体（单区间 SCI 查找承载）。
    virtual QVariant _run(scintillaeditor::ScintillaEditorWidget *editor) = 0;
};

// 对位 AddSelectionToNextFindMatchAction（:726，'editor.action.addSelectionToNextFindMatch'）。
class AddSelectionToNextFindMatchAction : public MultiCursorSelectionControllerAction
{
public:
    AddSelectionToNextFindMatchAction();

protected:
    QVariant _run(scintillaeditor::ScintillaEditorWidget *editor) override;
};

// 对位 AddSelectionToPreviousFindMatchAction（:750，'editor.action.addSelectionToPreviousFindMatch'）。
class AddSelectionToPreviousFindMatchAction : public MultiCursorSelectionControllerAction
{
public:
    AddSelectionToPreviousFindMatchAction();

protected:
    QVariant _run(scintillaeditor::ScintillaEditorWidget *editor) override;
};

// 对位 MoveSelectionToNextFindMatchAction（:769，'editor.action.moveSelectionToNextFindMatch'）。
class MoveSelectionToNextFindMatchAction : public MultiCursorSelectionControllerAction
{
public:
    MoveSelectionToNextFindMatchAction();

protected:
    QVariant _run(scintillaeditor::ScintillaEditorWidget *editor) override;
};

// 对位 MoveSelectionToPreviousFindMatchAction（:787，'editor.action.moveSelectionToPreviousFindMatch'）。
class MoveSelectionToPreviousFindMatchAction : public MultiCursorSelectionControllerAction
{
public:
    MoveSelectionToPreviousFindMatchAction();

protected:
    QVariant _run(scintillaeditor::ScintillaEditorWidget *editor) override;
};

// 对位 SelectHighlightsAction（:800，'editor.action.selectHighlights'）。
class SelectHighlightsAction : public MultiCursorSelectionControllerAction
{
public:
    SelectHighlightsAction();

protected:
    QVariant _run(scintillaeditor::ScintillaEditorWidget *editor) override;
};

// 对位 CompatChangeAll（:824，'editor.action.changeAll'）。
class CompatChangeAll : public MultiCursorSelectionControllerAction
{
public:
    CompatChangeAll();

protected:
    QVariant _run(scintillaeditor::ScintillaEditorWidget *editor) override;
};

// 对位 SelectionHighlighterState（:846）：高亮状态 + 缓存匹配（按版本复用）。
class SelectionHighlighterState
{
public:
    SelectionHighlighterState(int modelVersionId, QByteArray searchText, bool matchCase,
                              QList<core::Range> cachedFindMatches = {});
    QList<core::Range> findMatches() const; // :857

    int modelVersionId() const { return m_modelVersionId; }
    const QByteArray &searchText() const { return m_searchText; }

private:
    int m_modelVersionId;
    QByteArray m_searchText;
    bool m_matchCase;
    mutable QList<core::Range> m_cachedFindMatches;
};

// 对位 SelectionHighlighter（:878 implements IEditorContribution）：高亮当前词全部匹配。
class SelectionHighlighter
{
public:
    explicit SelectionHighlighter(scintillaeditor::ScintillaEditorWidget *editor);
    void highlight(const QByteArray &searchText, bool wholeWord, bool matchCase); // :890 highlight
    void clear();                                                                 // :900 clear

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    std::optional<SelectionHighlighterState> m_state;
};

// 对位 FocusCursorArgs（:1120）。
struct FocusCursorArgs
{
    QString source; // :1121 source?: string
};

// 对位 FocusNextCursor（:1124 extends EditorAction，'editor.action.focusNextCursor'）。
class FocusNextCursor : public EditorAction
{
public:
    FocusNextCursor();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 FocusPreviousCursor（:1162 extends EditorAction，'editor.action.focusPreviousCursor'）。
class FocusPreviousCursor : public EditorAction
{
public:
    FocusPreviousCursor();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

} // namespace nextpilot::plotscope::editor
