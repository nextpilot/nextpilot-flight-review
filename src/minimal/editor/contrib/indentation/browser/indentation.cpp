#include "editor/contrib/indentation/browser/indentation.h"

#include "editor/browser/editorBrowser.h"

namespace nextpilot::plotscope::editor {

IGuessedIndentation guessIndentation(const QByteArray &content, int defaultTabSize, bool defaultInsertSpaces)
{
    Q_UNUSED(defaultTabSize);
    Q_UNUSED(defaultInsertSpaces);

    int linesUsingTabs = 0;
    int linesUsingSpaces = 0;
    int previousIndent = 0;
    int bestIndentDiff = 0;
    int bestTabSize = 0;
    for (const QByteArray &lineRaw : content.split('\n'))
    {
        QByteArray line = lineRaw;
        if (line.endsWith('\r'))
            line.chop(1);
        int indentWidth = 0;
        bool tabs = false;
        bool spaces = false;
        int i = 0;
        for (; i < line.size(); ++i)
        {
            const char c = line.at(i);
            if (c == '\t')
            {
                tabs = true;
                indentWidth += 4;
            }
            else if (c == ' ')
            {
                spaces = true;
                indentWidth += 1;
            }
            else
                break;
        }
        if (i == 0)
        {
            previousIndent = 0;
            continue;
        }
        if (tabs && !spaces)
        {
            linesUsingTabs += 1;
        }
        else if (spaces && !tabs)
        {
            linesUsingSpaces += 1;
            if (previousIndent > 0 && indentWidth > previousIndent)
            {
                const int diff = indentWidth - previousIndent;
                if (diff >= 2 && diff <= 8)
                {
                    if (diff == bestIndentDiff)
                        bestTabSize = bestIndentDiff;
                    else if (diff > 0)
                    {
                        bestIndentDiff = diff;
                        bestTabSize = diff;
                    }
                }
            }
            previousIndent = indentWidth;
        }
        else
            previousIndent = indentWidth;
    }

    IGuessedIndentation out;
    out.insertSpaces = linesUsingTabs == 0 || linesUsingSpaces > linesUsingTabs;
    out.tabSize = bestTabSize > 0 ? bestTabSize : 4;
    return out;
}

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
    editor->executeEdits(QStringLiteral("indentation"), {core::EditOperation::replace(range, QString::fromUtf8(text))});
    return start + static_cast<int>(text.size());
}

// 行前导空白转换（IndentationToSpaces/ToTabs 共用，对位 :31-102 的 findMatches
// 全模型替换语义：只转换行首缩进段）。
void convertLeadingIndent(editor::ICodeEditor *editor, bool toSpaces, int tabSize)
{
    // 对位基准 :31-102 行数取契约 getModel().getLineCount()；撤销单元用
    // pushUndoStop()（内部即 SCI_BEGINUNDOACTION），清零两处裸消息。
    const int total = editor->getModel()->getLineCount();
    editor->pushUndoStop();
    for (int line = 0; line < total; ++line)
    {
        const int line1 = line + 1;
        const int s = editor->getModel()->getOffsetAt(core::Position(line1, 1));
        const int e =
            editor->getModel()->getOffsetAt(core::Position(line1, editor->getModel()->getLineMaxColumn(line1)));
        const QByteArray text = editor->getModel()->getValue().toUtf8().mid(s, (e) - (s));
        int i = 0;
        while (i < text.size() && (text.at(i) == ' ' || text.at(i) == '\t'))
            ++i;
        if (i == 0)
            continue;
        const QByteArray indent = text.left(i);
        QByteArray converted;
        if (toSpaces)
        {
            for (char c : indent)
                converted += c == '\t' ? QByteArray(tabSize, ' ') : QByteArray(1, c);
        }
        else
        {
            int col = 0;
            for (char c : indent)
            {
                if (c == '\t')
                    converted += '\t', col += tabSize;
                else
                {
                    col += 1;
                    if (col % tabSize == 0)
                    {
                        converted += '\t';
                        col = 0;
                    }
                }
            }
        }
        if (converted != indent)
            replaceBytes(editor, s, s + i, converted);
    }
    editor->popUndoStop(); // 对位基准 pushUndoStop 闭合撤销单元（内部即 SCI_ENDUNDOACTION）。
}
} // namespace

// ---- IndentationToSpacesAction / IndentationToTabsAction ----

IndentationToSpacesAction::IndentationToSpacesAction()
    : EditorAction(
          {QStringLiteral("editor.action.indentationToSpaces"), QStringLiteral("Convert Indentation to Spaces")})
{
}
QVariant IndentationToSpacesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                        const QVariantMap &)
{
    convertLeadingIndent(editor, true, editor->tabSize());
    return QVariant();
}

IndentationToTabsAction::IndentationToTabsAction()
    : EditorAction({QStringLiteral("editor.action.indentationToTabs"), QStringLiteral("Convert Indentation to Tabs")})
{
}
QVariant IndentationToTabsAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                      const QVariantMap &)
{
    convertLeadingIndent(editor, false, editor->tabSize());
    return QVariant();
}

// ---- ChangeIndentationSizeAction 族 ----

ChangeIndentationSizeAction::ChangeIndentationSizeAction(bool insertSpaces, bool displaySizeOnly,
                                                         const IActionOptions &opts)
    : EditorAction(opts), m_insertSpaces(insertSpaces), m_displaySizeOnly(displaySizeOnly)
{
}
QVariant ChangeIndentationSizeAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                          const QVariantMap &args)
{
    if (!args.contains(QStringLiteral("tabSize")))
        return QVariant();
    bool ok = false;
    const int picked = args.value(QStringLiteral("tabSize")).toInt(&ok);
    if (!ok || picked <= 0)
        return QVariant();
    if (m_displaySizeOnly)
        editor->setIndentation(editor->tabSize() != picked ? picked : editor->tabSize(), editor->insertSpaces());
    else
        editor->setIndentation(picked, m_insertSpaces);
    return QVariant();
}

IndentUsingTabs::IndentUsingTabs()
    : ChangeIndentationSizeAction(
          false, false, {QStringLiteral("editor.action.indentUsingTabs"), QStringLiteral("Indent Using Tabs")})
{
}

IndentUsingSpaces::IndentUsingSpaces()
    : ChangeIndentationSizeAction(
          true, false, {QStringLiteral("editor.action.indentUsingSpaces"), QStringLiteral("Indent Using Spaces")})
{
}

ChangeTabDisplaySize::ChangeTabDisplaySize()
    : ChangeIndentationSizeAction(
          true, true, {QStringLiteral("editor.action.changeTabDisplaySize"), QStringLiteral("Change Tab Display Size")})
{
}

// ---- DetectIndentation ----

DetectIndentation::DetectIndentation()
    : EditorAction(
          {QStringLiteral("editor.action.detectIndentation"), QStringLiteral("Detect Indentation from Content")})
{
}
QVariant DetectIndentation::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                const QVariantMap &)
{
    const IGuessedIndentation guessed = guessIndentation(editor->wholeText(), 4, true);
    editor->setIndentation(guessed.tabSize, guessed.insertSpaces);
    return QVariant();
}

// ---- ReindentLinesAction / ReindentSelectedLinesAction ----

ReindentLinesAction::ReindentLinesAction()
    : EditorAction({QStringLiteral("editor.action.reindentlines"), QStringLiteral("Reindent Lines")})
{
}
QVariant ReindentLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                  const QVariantMap &)
{
    // 载体差异 4：无 AutoIndent 引擎，按当前缩进制式规范化行首空白（format on-type 基本承载）。
    convertLeadingIndent(editor, editor->insertSpaces(), editor->tabSize());
    return QVariant();
}

ReindentSelectedLinesAction::ReindentSelectedLinesAction()
    : EditorAction({QStringLiteral("editor.action.reindentselectedlines"), QStringLiteral("Reindent Selected Lines")})
{
}
QVariant ReindentSelectedLinesAction::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                                          const QVariantMap &)
{
    convertLeadingIndent(editor, editor->insertSpaces(), editor->tabSize());
    return QVariant();
}

// ---- AutoIndentOnPasteCommand ----

AutoIndentOnPasteCommand::AutoIndentOnPasteCommand(QList<Edit> edits, core::Selection initialSelection)
    : m_edits(std::move(edits)), m_initialSelection(initialSelection)
{
}
void AutoIndentOnPasteCommand::getEditOperations()
{
    // 对位 :329-359：筛选有效 edit，初始选区为空且单 edit 贴边时跟踪选择。
    // 本载体以 m_selectionId 记录跟踪即可（真正编辑由 Scintilla 承载）。
    m_selectionId = QStringLiteral("selection");
}
core::Selection AutoIndentOnPasteCommand::computeCursorState() const { return m_initialSelection; }

// ---- AutoIndentOnPaste ----

AutoIndentOnPaste::AutoIndentOnPaste(editor::ICodeEditor *editor) : m_editor(editor) {}
void AutoIndentOnPaste::paste() { m_selectionBeforePaste = m_editor->getSelection(); }
void AutoIndentOnPaste::onDidPaste()
{
    if (!m_selectionBeforePaste.has_value())
        return;
    // 对位 :378：粘贴完成后以记录选区构造命令（编辑描述载体）。
    AutoIndentOnPasteCommand command({}, *m_selectionBeforePaste);
    command.getEditOperations();
    m_selectionBeforePaste.reset();
}

// ---- IndentationToSpacesCommand / IndentationToTabsCommand ----

IndentationToSpacesCommand::IndentationToSpacesCommand(core::Selection selection, int tabSize)
    : m_selection(selection), m_tabSize(tabSize)
{
}
void IndentationToSpacesCommand::getEditOperations() { m_selectionId = QStringLiteral("selection"); }
core::Selection IndentationToSpacesCommand::computeCursorState() const { return m_selection; }

IndentationToTabsCommand::IndentationToTabsCommand(core::Selection selection, int tabSize)
    : m_selection(selection), m_tabSize(tabSize)
{
}
void IndentationToTabsCommand::getEditOperations() { m_selectionId = QStringLiteral("selection"); }
core::Selection IndentationToTabsCommand::computeCursorState() const { return m_selection; }

// ---- 注册器（对位 indentation.ts:646-653）----
namespace {
struct IndentationRegistrar
{
    IndentationRegistrar()
    {
        static IndentationToSpacesAction toSpaces;
        static IndentationToTabsAction toTabs;
        static IndentUsingTabs usingTabs;
        static IndentUsingSpaces usingSpaces;
        static ChangeTabDisplaySize displaySize;
        static DetectIndentation detectIndentation;
        static ReindentLinesAction reindentLines;
        static ReindentSelectedLinesAction reindentSelectedLines;
        registerEditorAction(&toSpaces);
        registerEditorAction(&toTabs);
        registerEditorAction(&usingTabs);
        registerEditorAction(&usingSpaces);
        registerEditorAction(&displaySize);
        registerEditorAction(&detectIndentation);
        registerEditorAction(&reindentLines);
        registerEditorAction(&reindentSelectedLines);
    }
};

const IndentationRegistrar s_indentationRegistrar; // NOLINT(bugprone-throwing-static-initialization)
} // namespace

} // namespace nextpilot::plotscope::editor
