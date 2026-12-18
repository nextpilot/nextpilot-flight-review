#include "editor/contrib/insertFinalNewLine/browser/insertFinalNewLine.h"

#include "editor/browser/editorExtensions.h"
#include "editor/browser/editorBrowser.h"
#include "platform/contextkey/browser/contextKeyService.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

constexpr const char *kActionId = "editor.action.insertFinalNewLine";

// 严格对位基准 insertFinalNewLineCommand.ts:40-46 insertFinalNewLine(model)：
// 在 (lineCount, lineMaxColumn) 处插入 model.getEOL()。全部走 ICodeEditor/ITextModel 契约，
// SCI 消息收敛在 widget 的契约实现内，本贡献不再直连任何底层消息。
void insertFinalNewLine(editor::ICodeEditor *editor)
{
    auto *model = editor->getModel();
    if (!model)
        return;
    const int lineCount = model->getLineCount();
    const core::Position position(lineCount, model->getLineMaxColumn(lineCount));
    const auto op = core::EditOperation::insert(position, model->getEOL());
    editor->executeEdits(QString::fromLatin1(kActionId), {op});
}

// 对位 InsertFinalNewLineAction（insertFinalNewLine.ts:11）。
class InsertFinalNewLineAction final : public EditorAction
{
public:
    InsertFinalNewLineAction()
        : EditorAction({QString::fromLatin1(kActionId), QStringLiteral("Insert Final New Line"), QString(),
                        // 对位 insertFinalNewLine.ts:21 `precondition: EditorContextKeys.writable`
                        // （editorContextKeys.ts:48 `writable = readOnly.toNegated()`）。
                        // 键值由编辑器自己写（ScintillaEditorWidget：构造/updateOptions/焦点进入，
                        // 对位 codeEditorWidget.ts:2266），本处只按 context-key 面求值，不直接摸 model。
                        []() { return !editorReadonlyKey().getValue(commands::contextKeyService()); }})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        // 严格对位基准 insertFinalNewLine.ts:24-35：
        //   selection = editor.getSelection(); if null return;
        //   pushUndoStop(); executeCommands(id,[command]); pushUndoStop();
        // 选区保位由基准 command 的 trackSelection 承担；本仓无 command 管线，以
        // getSelection/setSelection 显式承载保位（载体差异 1），两侧撤销点一比一保留。
        if (!editor->hasModel())
            return QVariant();
        const core::Selection selection = editor->getSelection();
        editor->pushUndoStop();
        insertFinalNewLine(editor);
        editor->setSelection(selection);
        editor->pushUndoStop();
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
