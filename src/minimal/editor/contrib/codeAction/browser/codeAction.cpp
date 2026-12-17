#include "editor/contrib/codeAction/browser/codeAction.h"

#include <algorithm>
#include <utility>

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

// ---- codeAction.ts:42 ManagedCodeActionSet ----

ManagedCodeActionSet::ManagedCodeActionSet(QList<CodeActionItem> actions, QList<languagests::Command> documentation)
    : m_allActions(std::move(actions)), m_documentation(std::move(documentation))
{
    // 基准 :69：validActions = allActions.filter(!action.disabled)。
    for (const CodeActionItem &item : m_allActions)
    {
        if (item.action.disabled.isEmpty())
            m_validActions.append(item);
    }
}

bool ManagedCodeActionSet::hasAutoFix() const
{
    // 基准 :72-75：QuickFix.contains(kind) && isPreferred。
    const CodeActionKind quickFix = CodeActionKind::QuickFix();
    for (const CodeActionItem &item : m_validActions)
    {
        if (item.action.isPreferred && quickFix.contains(item.action.kind))
            return true;
    }
    return false;
}

bool ManagedCodeActionSet::hasAIFix() const
{
    // 基准 :76-78：validActions.some(isAI)。
    for (const CodeActionItem &item : m_validActions)
    {
        if (item.action.isAI)
            return true;
    }
    return false;
}

bool ManagedCodeActionSet::allAIFixes() const
{
    // 基准 :79-81：validActions.every(isAI)（空集 every = true）。
    for (const CodeActionItem &item : m_validActions)
    {
        if (!item.action.isAI)
            return false;
    }
    return true;
}

void ManagedCodeActionSet::sort()
{
    // 基准 :44-52 codeActionsPreferredComparator：preferred 排前，稳定排序。
    std::stable_sort(m_allActions.begin(), m_allActions.end(), [](const CodeActionItem &a, const CodeActionItem &b) {
        return a.action.isPreferred && !b.action.isPreferred;
    });
    m_validActions.clear();
    for (const CodeActionItem &item : m_allActions)
    {
        if (item.action.disabled.isEmpty())
            m_validActions.append(item);
    }
}

void ManagedCodeActionSet::dispose() {}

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

CodeActionSet getCodeActions(ScintillaEditorWidget *editor, const core::IRange &range, CodeActionTriggerType trigger,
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
    // 基准 :128 把 rangeOrSelection 原样交给 provider（其签名是类 Range，如 languages.ts:1187）；
    // 本仓入参按基准 :100 声明为 IRange，故此处按字段逐项拷贝成 core::Range（不经 4 参构造
    // 的起止归一，保持调用方给的区间原样）。
    core::Range providerRange;
    providerRange.startLineNumber = range.startLineNumber;
    providerRange.startColumn = range.startColumn;
    providerRange.endLineNumber = range.endLineNumber;
    providerRange.endColumn = range.endColumn;
    for (CodeActionProvider *provider : providers)
    {
        const QList<CodeAction> actions = provider->provideCodeActions(targetOf(editor), providerRange, context);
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
