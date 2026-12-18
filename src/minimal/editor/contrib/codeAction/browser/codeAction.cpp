#include "editor/contrib/codeAction/browser/codeAction.h"

#include <algorithm>
#include <utility>

#include "editor/browser/editorExtensions.h"
#include "editor/common/core/editOperation.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

OutlineTarget targetOf(editor::ICodeEditor *editor)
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
    const HierarchicalKind quickFix = CodeActionKind::QuickFix();
    for (const CodeActionItem &item : m_validActions)
    {
        if (item.action.isPreferred && !item.action.kind.isEmpty() &&
            quickFix.contains(HierarchicalKind(item.action.kind)))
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

// filtersAction 载体已归位基准 contrib/codeAction/common/types.ts（common/types.cpp 承载）。

CodeActionSet getCodeActions(editor::ICodeEditor *editor, const core::IRange &range, CodeActionTriggerType trigger,
                             const CodeActionFilter &filter)
{
    // 对位 codeAction.ts :100-160 getCodeActions：Auto 触发排除 notebook 类（:128-131）
    // → provider 逐个收集 → filtersAction 过滤（错误静默 = onUnexpectedExternalError 同构）。
    CodeActionSet out;
    if (!editor || !editor->hasModel())
        return out;
    CodeActionFilter effective = filter;
    if (trigger == CodeActionTriggerType::Auto)
        effective.excludes.append(CodeActionKind::Notebook());
    CodeActionContext context;
    context.trigger = trigger;
    context.only = effective.include ? effective.include->value : QString();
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
            {
                // validActions（未 disabled）与 allActions 同构 ManagedCodeActionSet 构造面。
                out.allActions.append(CodeActionItem{action});
                if (action.disabled.isEmpty())
                    out.validActions.append(CodeActionItem{action});
            }
        }
    }
    return out;
}

bool applyCodeAction(editor::ICodeEditor *editor, const CodeAction &action)
{
    // 对位 codeAction.ts :265-290 applyCodeAction：edit 非空才应用（无 edit = 仅命令类
    // action，返回 false 对位基准 undefined 面）。
    if (!action.hasEdit || action.edit.isEmpty())
        return false;
    // 对位基准 WorkspaceEdit → ISingleEditOperation[]，整批经 executeEdits 一次落地（单撤销单元）。
    QList<core::ISingleEditOperation> operations;
    operations.reserve(action.edit.size());
    for (const TextEdit &edit : action.edit)
    {
        const core::Range range(edit.range.startLineNumber, edit.range.startColumn, edit.range.endLineNumber,
                                edit.range.endColumn);
        operations.append(core::EditOperation::replace(range, edit.newText));
    }
    return editor->executeEdits(QStringLiteral("codeAction"), operations);
}

} // namespace nextpilot::plotscope::editor
