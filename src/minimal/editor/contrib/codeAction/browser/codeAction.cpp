#include "editor/contrib/codeAction/browser/codeAction.h"

#include "editor/browser/editorExtensions.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

OutlineTarget targetOf(ScintillaEditorWidget *editor)
{
    OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->content();
    return target;
}

} // namespace

bool filtersAction(const CodeActionFilter &filter, const CodeAction &action)
{
    // 对位 codeAction.ts filtersAction（common/types.js :40-90）：include 包含 + excludes
    // 不包含（CodeActionKind.contains 前缀层级语义）。
    if (!filter.include.isEmpty() && !CodeActionKind(filter.include).contains(action.kind))
        return false;
    for (const QString &ex : filter.excludes)
    {
        if (CodeActionKind(ex).contains(action.kind))
            return false;
    }
    return true;
}

CodeActionSet getCodeActions(ScintillaEditorWidget *editor, const Range &range, CodeActionTriggerType trigger,
                             const CodeActionFilter &filter)
{
    // 对位 codeAction.ts :100-160 getCodeActions：Auto 触发排除 notebook 类（:128-131）
    // → provider 逐个收集 → filtersAction 过滤（错误静默 = onUnexpectedExternalError 同构）。
    CodeActionSet out;
    if (!editor || !editor->hasModel())
        return out;
    CodeActionFilter effective = filter;
    if (trigger == CodeActionTriggerType::Auto)
        effective.excludes.append(CodeActionKind::Notebook().value());
    CodeActionContext context;
    context.trigger = trigger;
    context.only = effective.include;
    const QList<CodeActionProvider *> providers = codeActionProviderRegistry().orderedFor(editor->languageId());
    for (CodeActionProvider *provider : providers)
    {
        const QList<CodeAction> actions = provider->provideCodeActions(targetOf(editor), range, context);
        for (const CodeAction &action : actions)
        {
            if (filtersAction(effective, action))
                out.actions.append(CodeActionItem{action});
        }
    }
    return out;
}

bool applyCodeAction(ScintillaEditorWidget *editor, const CodeAction &action)
{
    // 对位 codeAction.ts :265-290 applyCodeAction：edit 非空才应用（无 edit = 仅命令类
    // action，返回 false 对位基准 undefined 面）。
    if (!action.hasEdit || action.edit.isEmpty())
        return false;
    editor->send(SCI_BEGINUNDOACTION);
    // 基准按位置降序应用防偏移（formattingEdit.ts 同款）。
    QList<TextEdit> sorted = action.edit;
    std::sort(sorted.begin(), sorted.end(), [](const TextEdit &a, const TextEdit &b) {
        if (a.range.startLineNumber != b.range.startLineNumber)
            return a.range.startLineNumber > b.range.startLineNumber;
        return a.range.startColumn > b.range.startColumn;
    });
    for (const TextEdit &edit : sorted)
    {
        const int start =
            static_cast<int>(editor->positionFromLineColumn(edit.range.startLineNumber, edit.range.startColumn));
        const int end =
            static_cast<int>(editor->positionFromLineColumn(edit.range.endLineNumber, edit.range.endColumn));
        scintillaEdit::replaceRange(editor, start, end, edit.newText.toUtf8());
    }
    editor->send(SCI_ENDUNDOACTION);
    return true;
}

} // namespace nextpilot::plotscope::editor
