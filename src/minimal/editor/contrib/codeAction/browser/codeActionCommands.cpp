#include "editor/contrib/codeAction/browser/codeActionCommands.h"

#include "editor/contrib/codeAction/browser/lightBulbWidget.h"

#include <QAction>
#include <QCursor>
#include <QMenu>

#include "editor/browser/editorExtensions.h"


namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

// 选区 Range（1 基四元，对位 triggerCodeActionsForEditorSelection 的 editor.getSelection）。
core::IRange selectionRangeOf(editor::ICodeEditor *editor)
{
    const core::Selection sel = editor->getSelection();
    core::IRange r;
    r.startLineNumber = sel.startLineNumber;
    r.startColumn = sel.startColumn;
    r.endLineNumber = sel.endLineNumber;
    r.endColumn = sel.endColumn;
    return r;
}

} // namespace

void parseCodeActionCommandArgs(const QVariantMap &userArgs, CodeActionFilter &filter, CodeActionAutoApply &autoApply,
                                bool &preferred)
{
    // 对位 CodeActionCommandArgs.fromUser（common/types.ts:132）：缺省
    // {kind: 空, apply: IfSingle, preferred: false}。kind 写入 filter.include，
    // preferred 走 CodeActionFilter.onlyIncludePreferredActions（types.ts:54）。
    const CodeActionCommandArgs parsed =
        CodeActionCommandArgs::fromUser(userArgs, HierarchicalKind(QString()), CodeActionAutoApply::IfSingle);
    if (!parsed.kind().value.isEmpty())
        filter.include = parsed.kind();
    autoApply = parsed.apply();
    preferred = parsed.preferred();
}

int manualTriggerAtCurrentPosition(editor::ICodeEditor *editor, const CodeActionFilter &filter,
                                   CodeActionAutoApply autoApply)
{
    // 对位 codeActionController.ts :47-80 manualTriggerAtCurrentPosition：收集 →
    // autoApply 语义应用 → 无动作时状态栏提示（noneMessage 面，载体：notifyStatusChanged）。
    if (!editor || !editor->hasModel())
        return 0;
    const CodeActionSet actions =
        getCodeActions(editor, selectionRangeOf(editor), CodeActionTriggerType::Invoke, filter);
    if (autoApply == CodeActionAutoApply::Never || actions.validActions.isEmpty())
    {
        editor->notifyStatusChanged(); // 载体差异 1：呈现面收敛为状态栏（noneMessage gap）
        return 0;
    }
    if (autoApply == CodeActionAutoApply::IfSingle && actions.validActions.size() != 1)
        return 0;
    // First / IfSingle：应用首个（唯一）命中。
    const CodeActionItem &item = actions.validActions.first();
    return applyCodeAction(editor, item.action) ? 1 : 0;
}

namespace {

// 对位 :58-96 triggerCodeActionsForEditorSelection 骨架（filter/apply 由子类定制）。
class CodeActionTriggerActionBase : public EditorAction
{
public:
    using EditorAction::EditorAction;

    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &args) override
    {
        CodeActionFilter filter;
        CodeActionAutoApply autoApply = CodeActionAutoApply::IfSingle;
        bool preferred = false;
        parseCodeActionCommandArgs(args, filter, autoApply, preferred);
        // 基准 :126/220：preferred → onlyIncludePreferredActions（types.ts:54）。
        filter.onlyIncludePreferredActions = preferred;
        return manualTriggerAtCurrentPosition(editor, filter, autoApply);
    }
};

// QuickFixAction（:69，'editor.action.quickFix'，"Quick Fix..."）。
// 基准 :93 filter = undefined（无 include 面）。
class QuickFixAction final : public CodeActionTriggerActionBase
{
public:
    QuickFixAction()
        : CodeActionTriggerActionBase({QStringLiteral("editor.action.quickFix"), QStringLiteral("Quick Fix...")})
    {
    }
};

// RefactorAction（:133，'editor.action.refactor'，"Refactor..."）。
// 基准 :176：include = Refactor.contains(args.kind) ? args.kind : HierarchicalKind.None。
class RefactorAction final : public CodeActionTriggerActionBase
{
public:
    RefactorAction()
        : CodeActionTriggerActionBase({QStringLiteral("editor.action.refactor"), QStringLiteral("Refactor...")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &a, editor::ICodeEditor *editor,
                 const QVariantMap &args) override
    {
        QVariantMap scoped = args;
        const QString kind = scoped.value(QStringLiteral("kind")).toString();
        const HierarchicalKind effective = kind.isEmpty() ? CodeActionKind::Refactor() : HierarchicalKind(kind);
        scoped.insert(QStringLiteral("kind"),
                      CodeActionKind::Refactor().contains(effective) ? kind : HierarchicalKind::None.value);
        return CodeActionTriggerActionBase::run(a, editor, scoped);
    }
};

// SourceAction（:183，'editor.action.sourceAction'，"Source Action..."）。
class SourceAction final : public CodeActionTriggerActionBase
{
public:
    SourceAction()
        : CodeActionTriggerActionBase(
              {QStringLiteral("editor.action.sourceAction"), QStringLiteral("Source Action...")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &a, editor::ICodeEditor *editor,
                 const QVariantMap &args) override
    {
        QVariantMap scoped = args;
        const QString kind = scoped.value(QStringLiteral("kind")).toString();
        const HierarchicalKind effective = kind.isEmpty() ? CodeActionKind::Source() : HierarchicalKind(kind);
        scoped.insert(QStringLiteral("kind"),
                      CodeActionKind::Source().contains(effective) ? kind : HierarchicalKind::None.value);
        return CodeActionTriggerActionBase::run(a, editor, scoped);
    }
};

// OrganizeImportsAction（:226，'editor.action.organizeImports'）。
// 基准 :245：{include: SourceOrganizeImports, includeSourceActions: true}，apply=IfSingle。
class OrganizeImportsAction final : public CodeActionTriggerActionBase
{
public:
    OrganizeImportsAction()
        : CodeActionTriggerActionBase(
              {QStringLiteral("editor.action.organizeImports"), QStringLiteral("Organize Imports")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        CodeActionFilter filter;
        filter.include = CodeActionKind::SourceOrganizeImports();
        filter.includeSourceActions = true;
        return manualTriggerAtCurrentPosition(editor, filter, CodeActionAutoApply::IfSingle); // 基准 :246
    }
};

// FixAllAction（:254，'editor.action.fixAll'）。
// 基准 :272：{include: SourceFixAll, includeSourceActions: true}，apply=IfSingle。
class FixAllAction final : public CodeActionTriggerActionBase
{
public:
    FixAllAction() : CodeActionTriggerActionBase({QStringLiteral("editor.action.fixAll"), QStringLiteral("Fix All")}) {}
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        CodeActionFilter filter;
        filter.include = CodeActionKind::SourceFixAll();
        filter.includeSourceActions = true;
        return manualTriggerAtCurrentPosition(editor, filter, CodeActionAutoApply::IfSingle); // 基准 :273
    }
};

// AutoFixAction（:274，'editor.action.autoFix'）。
// 基准 :296-300：{include: QuickFix, onlyIncludePreferredActions: true}，apply=IfSingle。
class AutoFixAction final : public CodeActionTriggerActionBase
{
public:
    AutoFixAction()
        : CodeActionTriggerActionBase({QStringLiteral("editor.action.autoFix"), QStringLiteral("Auto Fix...")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
    {
        CodeActionFilter filter;
        filter.include = CodeActionKind::QuickFix();
        filter.onlyIncludePreferredActions = true;
        return manualTriggerAtCurrentPosition(editor, filter, CodeActionAutoApply::IfSingle); // 基准 :301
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
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor,
                              const QVariantMap &args) override
    {
        // 基准 :115-128：{include: args.kind, includeSourceActions: true,
        // onlyIncludePreferredActions: args.preferred}。
        CodeActionFilter filter;
        CodeActionAutoApply autoApply = CodeActionAutoApply::IfSingle;
        bool preferred = false;
        parseCodeActionCommandArgs(args, filter, autoApply, preferred);
        filter.includeSourceActions = true;
        filter.onlyIncludePreferredActions = preferred;
        return manualTriggerAtCurrentPosition(editor, filter, autoApply);
    }
};

namespace {

// 对位 codeActionModel.ts :120 CodeActionModel + lightBulbWidget 装配
// （'editor.contrib.quickFixEditor' 类贡献面）：
// 光标漂移 → 当行 quickfix 探测 → 灯泡呈现；灯泡点击 → QMenu 快速修复面
// （载体差异 2：quick pick UI 收敛为 QMenu）。
class QuickFixLightBulbContribution final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.quickFixEditor";

    explicit QuickFixLightBulbContribution(editor::ICodeEditor *editor, QObject *parent = nullptr)
        : QObject(parent), m_editor(editor), m_bulb(new LightBulbWidget(editor, this))
    {
        m_disposables.add(editor->onDidChangeCursorSelection([this](const auto &) { updateBulb(); }));
        // 灯泡点击 → QMenu（载体差异 2）。
        connect(m_bulb, &LightBulbWidget::clicked, this, [this]() { showQuickFixMenu(); });
    }

    void dispose() override
    {
        m_disposables.dispose();
        m_editor = nullptr;
    }

    static QuickFixLightBulbContribution *get(editor::ICodeEditor *editor)
    {
        return static_cast<QuickFixLightBulbContribution *>(editor->getContribution(QString::fromUtf8(ID)));
    }

private:
    void updateBulb()
    {
        if (!m_editor || !m_editor->hasModel())
            return;
        const int line1 = m_editor->currentLine() + 1;
        const int column1 = m_editor->currentColumn() + 1;
        core::IRange range;
        range.startLineNumber = line1;
        range.startColumn = column1;
        range.endLineNumber = line1;
        range.endColumn = column1;
        // 对位基准 :60 行更新面：当行 quickfix 探测（Auto 触发 + quickfix kind 门）。
        CodeActionFilter filter;
        filter.include = CodeActionKind::QuickFix();
        const CodeActionSet actions = getCodeActions(m_editor, range, CodeActionTriggerType::Auto, filter);
        m_currentLine = line1;
        m_cachedActions = actions.validActions;
        m_bulb->updateAtLine(line1, !actions.validActions.isEmpty());
    }

    void showQuickFixMenu()
    {
        // 对位基准 quickFix 呈现面（quick pick）→ QMenu 承载（载体差异 2）。
        if (!m_editor || m_cachedActions.isEmpty())
            return;
        QMenu menu(m_editor->getDomNode());
        QList<QAction *> synced;
        for (const CodeActionItem &item : m_cachedActions)
        {
            QAction *act = menu.addAction(item.action.title);
            const CodeAction snapshot = item.action;
            connect(act, &QAction::triggered, this, [this, snapshot]() { applyCodeAction(m_editor, snapshot); });
            synced.append(act);
        }
        menu.exec(QCursor::pos());
    }

    editor::ICodeEditor *m_editor = nullptr;
    LightBulbWidget *m_bulb = nullptr;
    base::DisposableStore m_disposables;
    int m_currentLine = 0;
    QList<CodeActionItem> m_cachedActions;
};

struct QuickFixLightBulbRegistrar
{
    QuickFixLightBulbRegistrar()
    {
        registerEditorContribution(
            QStringLiteral("editor.contrib.quickFixEditor"),
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new QuickFixLightBulbContribution(editor, editor->getDomNode());
            },
            EditorContributionInstantiation::BeforeFirstInteraction);
    }
};

const QuickFixLightBulbRegistrar s_quickFixLightBulbRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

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
