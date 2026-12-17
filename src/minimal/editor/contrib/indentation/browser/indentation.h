#pragma once

// indentation.h —— 对位 VSCode `editor/contrib/indentation/browser/indentation.ts`
// （1.148.0，653 行）：缩进转换/探测/重排命令面。
//
// 基准具名契约（一比一，含继承链）：
//   IndentationToSpacesAction(:31)/IndentationToTabsAction(:67)
//   ChangeIndentationSizeAction(:103) → IndentUsingTabs(:161)/IndentUsingSpaces(:177)/
//   ChangeTabDisplaySize(:193)/DetectIndentation(:209)
//   ReindentLinesAction(:237)/ReindentSelectedLinesAction(:266)
//   AutoIndentOnPasteCommand(:322 implements ICommand)/AutoIndentOnPaste(:369 IEditorContribution)
//   IndentationToSpacesCommand(:613)/IndentationToTabsCommand(:629 implements ICommand)。
//
// 载体差异（登记）：
//   1. 转换/重排经 ScintillaEditUtil 行前导空白处理（对位 findMatches 全模型替换）。
//   2. ChangeIndentationSizeAction quick pick → args["tabSize"] 直设（无宿主选择器静默）。
//   3. ICommand 编辑操作器 → 本仓以编辑描述载体（selection + tabSize + edits）承载，
//      getEditOperations/computeCursorState 语义落 Scintilla 编辑入口。
//   4. ReindentLines 依赖 AutoIndent 引擎，本仓以 format on-type 基本承载。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 对位 guessIndentation（base/common/guessIndentation.ts:14）：返回值对位
// IGuessedIndentation { insertSpaces, tabSize }。
struct IGuessedIndentation
{
    bool insertSpaces = true;
    int tabSize = 4;
};

IGuessedIndentation guessIndentation(const QByteArray &content, int defaultTabSize, bool defaultInsertSpaces);

// 对位 IndentationToSpacesAction（:31，'editor.action.indentationToSpaces'）。
class IndentationToSpacesAction : public EditorAction
{
public:
    IndentationToSpacesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 IndentationToTabsAction（:67，'editor.action.indentationToTabs'）。
class IndentationToTabsAction : public EditorAction
{
public:
    IndentationToTabsAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 ChangeIndentationSizeAction（:103 extends EditorAction）。
class ChangeIndentationSizeAction : public EditorAction
{
public:
    ChangeIndentationSizeAction(bool insertSpaces, bool displaySizeOnly, const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    bool m_insertSpaces;
    bool m_displaySizeOnly;
};

// 对位 IndentUsingTabs（:161 extends ChangeIndentationSizeAction，'editor.action.indentUsingTabs'）。
class IndentUsingTabs : public ChangeIndentationSizeAction
{
public:
    IndentUsingTabs();
    static constexpr const char *ID = "editor.action.indentUsingTabs";
};

// 对位 IndentUsingSpaces（:177 extends ChangeIndentationSizeAction，'editor.action.indentUsingSpaces'）。
class IndentUsingSpaces : public ChangeIndentationSizeAction
{
public:
    IndentUsingSpaces();
    static constexpr const char *ID = "editor.action.indentUsingSpaces";
};

// 对位 ChangeTabDisplaySize（:193 extends ChangeIndentationSizeAction，'editor.action.changeTabDisplaySize'）。
class ChangeTabDisplaySize : public ChangeIndentationSizeAction
{
public:
    ChangeTabDisplaySize();
    static constexpr const char *ID = "editor.action.changeTabDisplaySize";
};

// 对位 DetectIndentation（:209 extends EditorAction，'editor.action.detectIndentation'）。
class DetectIndentation : public EditorAction
{
public:
    DetectIndentation();
    static constexpr const char *ID = "editor.action.detectIndentation";
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 ReindentLinesAction（:237，'editor.action.reindentlines'）。
class ReindentLinesAction : public EditorAction
{
public:
    ReindentLinesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 ReindentSelectedLinesAction（:266，'editor.action.reindentselectedlines'）。
class ReindentSelectedLinesAction : public EditorAction
{
public:
    ReindentSelectedLinesAction();
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;
};

// 对位 AutoIndentOnPasteCommand（:322 implements ICommand）：一次粘贴的编辑描述载体。
// edits = {range(text), text, eol?}；initialSelection = 初始选区。
class AutoIndentOnPasteCommand
{
public:
    struct Edit
    {
        QString range; // IRange 序列化（startLineNumber,startColumn,endLineNumber,endColumn）
        QString text;
        QString eol; // 空 = 未传
    };
    AutoIndentOnPasteCommand(QList<Edit> edits, core::Selection initialSelection);
    void getEditOperations();                   // :329
    core::Selection computeCursorState() const; // :362

    QList<Edit> edits() const { return m_edits; }

private:
    QList<Edit> m_edits;
    core::Selection m_initialSelection;
    QString m_selectionId;
};

// 对位 AutoIndentOnPaste（:369 implements IEditorContribution）：粘贴后自动缩进贡献。
class AutoIndentOnPaste
{
public:
    static constexpr const char *ID = "editor.contrib.autoIndentOnPaste";
    explicit AutoIndentOnPaste(scintillaeditor::ScintillaEditorWidget *editor);
    // 对位 :371 paste：进入粘贴时记录编辑器状态。
    void paste();
    // 对位 :378 onDidPaste：粘贴后生成 AutoIndentOnPasteCommand 并应用。
    void onDidPaste();

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    std::optional<core::Selection> m_selectionBeforePaste;
};

// 对位 IndentationToSpacesCommand（:613 implements ICommand）：缩进转空格编辑描述。
class IndentationToSpacesCommand
{
public:
    IndentationToSpacesCommand(core::Selection selection, int tabSize);
    void getEditOperations();                   // :617
    core::Selection computeCursorState() const; // :625
    core::Selection selection() const { return m_selection; }
    int tabSize() const { return m_tabSize; }

private:
    core::Selection m_selection;
    int m_tabSize;
    QString m_selectionId;
};

// 对位 IndentationToTabsCommand（:629 implements ICommand）：缩进转 tab 编辑描述。
class IndentationToTabsCommand
{
public:
    IndentationToTabsCommand(core::Selection selection, int tabSize);
    void getEditOperations();                   // :633
    core::Selection computeCursorState() const; // :641
    core::Selection selection() const { return m_selection; }
    int tabSize() const { return m_tabSize; }

private:
    core::Selection m_selection;
    int m_tabSize;
    QString m_selectionId;
};

} // namespace nextpilot::plotscope::editor
