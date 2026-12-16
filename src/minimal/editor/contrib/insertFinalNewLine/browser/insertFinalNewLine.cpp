#include "editor/contrib/insertFinalNewLine/browser/insertFinalNewLine.h"

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// insertFinalNewLineCommand.ts:35-39 insertFinalNewLine 生成函数承载：文档末尾
// (lineCount, lineMaxColumn) 处插入 EOL（基准无条件插入语义，一比一保留）。
bool insertFinalNewLine(ScintillaEditorWidget *editor)
{
    const QByteArray eol(editor->send(SCI_GETEOLMODE) == SC_EOL_CRLF ? "\r\n"
                         : editor->send(SCI_GETEOLMODE) == SC_EOL_CR ? "\r"
                                                                     : "\n");
    const int docEnd = static_cast<int>(editor->send(SCI_GETLENGTH));
    scintillaEdit::replaceRange(editor, docEnd, docEnd, eol); // undo 组内置
    return true;
}

// 对位 InsertFinalNewLineAction（insertFinalNewLine.ts:11）。
class InsertFinalNewLineAction final : public EditorAction
{
public:
    InsertFinalNewLineAction()
        : EditorAction({QStringLiteral("editor.action.insertFinalNewLine"), QStringLiteral("Insert Final New Line")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :24-28：取选区 → 命令插入 → 恢复原选区（trackSelection 保位，载体差异 1）。
        const int selAnchor = static_cast<int>(editor->send(SCI_GETANCHOR));
        const int selCaret = static_cast<int>(editor->send(SCI_GETCURRENTPOS));
        insertFinalNewLine(editor);
        editor->send(SCI_SETSEL, selAnchor, selCaret);
        return QVariant();
    }
};

class InsertFinalNewLineRegistrar
{
public:
    InsertFinalNewLineRegistrar()
    {
        static InsertFinalNewLineAction insert;
        registerEditorAction(&insert);
    }
};

const InsertFinalNewLineRegistrar s_insertFinalNewLineRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
