#include "editor/contrib/codeAction/browser/codeActionCommands.h"

#include "editor/browser/editorExtensions.h"

#include "editor/browser/widget/scintilla/ScintillaEditUtil.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 CodeActionAutoApply（codeAction.ts :40 系）：First/IfSingle/Never。
constexpr int kApplyNever = 0;
constexpr int kApplyFirst = 1;
constexpr int kApplyIfSingle = 2;

// 选区 Range（1 基四元，对位 triggerCodeActionsForEditorSelection 的 editor.getSelection）。
Range selectionRangeOf(ScintillaEditorWidget *editor)
{
    const core::Selection sel = editor->getSelection();
    Range r;
    r.startLineNumber = sel.startLineNumber;
    r.startColumn = sel.startColumn;
    r.endLineNumber = sel.endLineNumber;
    r.endColumn = sel.endColumn;
    return r;
}

} // namespace

void parseCodeActionCommandArgs(const QVariantMap &userArgs, CodeActionFilter &filter, int &autoApply,
                                bool &preferred)
{
    // 对位 CodeActionCommandArgs.fromUser（codeAction.ts :200-260）：缺省
    // {kind: 空, apply: IfSingle, preferred: false}（基准 :40-46 默认值同构）。
    const QString kind = userArgs.value(QStringLiteral("kind")).toString();
    if (!kind.isEmpty())
        filter.include = kind;
    const QString apply = userArgs.value(QStringLiteral("apply")).toString();
    if (apply == QStringLiteral("first"))
        autoApply = kApplyFirst;
    else if (apply == QStringLiteral("never"))
        autoApply = kApplyNever;
    else
        autoApply = kApplyIfSingle;
    preferred = userArgs.value(QStringLiteral("preferred"), false).toBool();
}

int manualTriggerAtCurrentPosition(ScintillaEditorWidget *editor, const CodeActionFilter &filter, int autoApply)
{
    // 对位 codeActionController.ts :47-80 manualTriggerAtCurrentPosition：收集 →
    // autoApply 语义应用 → 无动作时状态栏提示（noneMessage 面，载体：notifyStatusChanged）。
    if (!editor || !editor->hasModel())
        return 0;
    const CodeActionSet actions = getCodeActions(editor, selectionRangeOf(editor),
                                                 CodeActionTriggerType::Invoke, filter);
    if (autoApply == kApplyNever || actions.actions.isEmpty())
    {
        editor->notifyStatusChanged(); // 载体差异 1：呈现面收敛为状态栏（noneMessage gap）
        return 0;
    }
    if (autoApply == kApplyIfSingle && actions.actions.size() != 1)
        return 0;
    // First / IfSingle：应用首个（唯一）命中。
    const CodeActionItem &item = actions.actions.first();
    return applyCodeAction(editor, item.action) ? 1 : 0;
}

namespace {

// 对位 :58-96 triggerCodeActionsForEditorSelection 骨架（filter/apply 由子类定制）。
class CodeActionTriggerActionBase : public EditorAction
{
public:
    using EditorAction::EditorAction;

    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                 const QVariantMap &args) override
    {
        CodeActionFilter filter;
        int autoApply = kApplyIfSingle;
        bool preferred = false;
        parseCodeActionCommandArgs(args, filter, autoApply, preferred);
        if (preferred)
            filter.include = QString(); // preferred 过滤载体：include 复位（基准
                                        // onlyIncludePreferredActions 呈现面 gap）
        return manualTriggerAtCurrentPosition(editor, filter, autoApply);
    }
};

// QuickFixAction（:69，'editor.action.quickFix'，"Quick Fix..."）。
class QuickFixAction final : public CodeActionTriggerActionBase
{
public:
    QuickFixAction()
        : CodeActionTriggerActionBase({QStringLiteral("editor.action.quickFix"), QStringLiteral("Quick Fix...")})
    {
    }
};

// RefactorAction（:133，'editor.action.refactor'，"Refactor..."，include=refactor）。
class RefactorAction final : public CodeActionTriggerActionBase
{
public:
    RefactorAction()
        : CodeActionTriggerActionBase({QStringLiteral("editor.action.refactor"), QStringLiteral("Refactor...")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &a, ScintillaEditorWidget *editor,
                 const QVariantMap &args) override
    {
        QVariantMap scoped = args;
        const QString kind = scoped.value(QStringLiteral("kind")).toString();
        scoped.insert(QStringLiteral("kind"),
                      CodeActionKind::Refactor().contains(CodeActionKind(kind.isEmpty()
                                                                              ? CodeActionKind::Refactor().value()
                                                                              : kind))
                          ? kind
                          : CodeActionKind::Refactor().value()); // 基准 :44-46 contains 判定
        return CodeActionTriggerActionBase::run(a, editor, scoped);
    }
};

// SourceAction（:183，'editor.action.sourceAction'，"Source Action..."）。
class SourceAction final : public CodeActionTriggerActionBase
{
public:
    SourceAction()
        : CodeActionTriggerActionBase({QStringLiteral("editor.action.sourceAction"),
                                       QStringLiteral("Source Action...")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &a, ScintillaEditorWidget *editor,
                 const QVariantMap &args) override
    {
        QVariantMap scoped = args;
        const QString kind = scoped.value(QStringLiteral("kind")).toString();
        scoped.insert(QStringLiteral("kind"),
                      CodeActionKind::Source().contains(CodeActionKind(kind.isEmpty()
                                                                          ? CodeActionKind::Source().value()
                                                                          : kind))
                          ? kind
                          : CodeActionKind::Source().value());
        return CodeActionTriggerActionBase::run(a, editor, scoped);
    }
};

// OrganizeImportsAction（:226，'editor.action.organizeImports'）。
class OrganizeImportsAction final : public CodeActionTriggerActionBase
{
public:
    OrganizeImportsAction()
        : CodeActionTriggerActionBase({QStringLiteral("editor.action.organizeImports"),
                                       QStringLiteral("Organize Imports")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                 const QVariantMap &) override
    {
        CodeActionFilter filter;
        filter.include = CodeActionKind::SourceOrganizeImports().value();
        return manualTriggerAtCurrentPosition(editor, filter, kApplyFirst); // 基准 apply=First（:252）
    }
};

// FixAllAction（:254，'editor.action.fixAll'）。
class FixAllAction final : public CodeActionTriggerActionBase
{
public:
    FixAllAction() : CodeActionTriggerActionBase({QStringLiteral("editor.action.fixAll"), QStringLiteral("Fix All")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                 const QVariantMap &) override
    {
        CodeActionFilter filter;
        filter.include = CodeActionKind::SourceFixAll().value();
        return manualTriggerAtCurrentPosition(editor, filter, kApplyFirst); // 基准 apply=First（:268-270）
    }
};

// AutoFixAction（:274，'editor.action.autoFix'）。
class AutoFixAction final : public CodeActionTriggerActionBase
{
public:
    AutoFixAction() : CodeActionTriggerActionBase({QStringLiteral("editor.action.autoFix"), QStringLiteral("Auto Fix...")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                 const QVariantMap &) override
    {
        CodeActionFilter filter;
        filter.include = CodeActionKind::QuickFix().value();
        return manualTriggerAtCurrentPosition(editor, filter, kApplyFirst); // 基准 apply=First（:296）
    }
};

// 对位 :97-130 CodeActionCommand（'editor.action.codeAction'，argsSchema 三参）。
class CodeActionCommand final : public EditorCommand
{
public:
    CodeActionCommand()
        : EditorCommand(ICommandOptions{QStringLiteral("editor.action.codeAction"), std::function<bool()>(),
                                        QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &args) override
    {
        CodeActionFilter filter;
        int autoApply = kApplyIfSingle;
        bool preferred = false;
        parseCodeActionCommandArgs(args, filter, autoApply, preferred);
        return manualTriggerAtCurrentPosition(editor, filter, autoApply);
    }
};

struct CodeActionCommandsRegistrar
{
    CodeActionCommandsRegistrar()
    {
        static QuickFixAction quickFix;
        static RefactorAction refactor;
        static SourceAction source;
        static OrganizeImportsAction organizeImports;
        static FixAllAction fixAll;
        static AutoFixAction autoFix;
        registerEditorAction(&quickFix);
        registerEditorAction(&refactor);
        registerEditorAction(&source);
        registerEditorAction(&organizeImports);
        registerEditorAction(&fixAll);
        registerEditorAction(&autoFix);
        registerEditorCommand(new CodeActionCommand());
    }
};

const CodeActionCommandsRegistrar s_codeActionCommandsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
