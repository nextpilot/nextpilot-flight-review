#include "editor/contrib/gotoSymbol/browser/goToCommands.h"

#include "editor/browser/editorExtensions.h"
#include "platform/commands/common/commands.h"

#include "editor/contrib/gotoSymbol/browser/goToSymbol.h"
#include "editor/contrib/gotoSymbol/browser/peek/referencesController.h"
#include "editor/contrib/gotoSymbol/browser/referencesModel.h"
#include "editor/contrib/gotoSymbol/browser/symbolNavigation.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 :200 moveToLocation（goto 分支）：首目标 reveal。
void moveToLocation(ScintillaEditorWidget *editor, const QList<LocationLink> &links)
{
    if (links.isEmpty())
        return;
    const LocationLink &link = links.first();
    const Range &sel = link.hasTargetSelectionRange ? link.targetSelectionRange : link.range;
    editor->send(SCI_SETCURRENTPOS, editor->positionFromLineColumn(sel.startLineNumber, sel.startColumn));
    editor->revealPosition(sel.startLineNumber, sel.startColumn);
}

// 对位 :230 openReferenceWidget（peek 分支）。
void openReferenceWidget(ScintillaEditorWidget *editor, const QList<LocationLink> &links,
                         const QString &title = QString())
{
    ReferencesController *controller = ReferencesController::get(editor);
    if (!controller)
        return;
    ReferencesModel model(links, title);
    controller->toggleWidget(model);
    // 对位 SymbolNavigationService.put（基准 :240 gotoLocation peek 分支后的记账面）。
    SymbolNavigationService::instance().put(model);
}

// 对位 :75-250 SymbolNavigationAction：取结果 → goto/peek 双分支。
class SymbolNavigationActionBase : public EditorAction
{
public:
    SymbolNavigationActionBase(const QString &id, const QString &label, SymbolNavigationKind kind, bool peek)
        : EditorAction({id, label}), m_kind(kind), m_peek(peek)
    {
    }

    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (!editor->hasModel())
            return QVariant();
        const int line1 = editor->currentLine();
        const int column1 = editor->currentColumn();
        QList<LocationLink> links;
        switch (m_kind)
        {
            case SymbolNavigationKind::Definition: links = getDefinitionsAtPosition(editor, line1, column1); break;
            case SymbolNavigationKind::Declaration: links = getDeclarationsAtPosition(editor, line1, column1); break;
            case SymbolNavigationKind::Implementation:
                links = getImplementationsAtPosition(editor, line1, column1);
                break;
            case SymbolNavigationKind::TypeDefinition:
                links = getTypeDefinitionsAtPosition(editor, line1, column1);
                break;
            case SymbolNavigationKind::References: links = getReferencesAtPosition(editor, line1, column1); break;
        }
        // 对位 :210-250：peek 分支；goto 分支首目标 moveToLocation。
        if (m_peek)
            openReferenceWidget(editor, sortedAndDeduped(links), label());
        else
            moveToLocation(editor, links);
        return QVariant();
    }

private:
    SymbolNavigationKind m_kind;
    bool m_peek;
};

} // namespace

namespace {

// ---- 对位 :274-840 registerAction2 五类 15 动作（id/label 逐字） ----

// DefinitionAction 三变体（:274/:314/:343）。
class GoToDefinitionAction final : public SymbolNavigationActionBase
{
public:
    GoToDefinitionAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.revealDefinition"),
                                     QStringLiteral("Go to Definition"), SymbolNavigationKind::Definition, false)
    {
    }
};
class RevealDefinitionAsideAction final : public SymbolNavigationActionBase
{
public:
    RevealDefinitionAsideAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.revealDefinitionAside"),
                                     QStringLiteral("Open Definition in Side Editor"), SymbolNavigationKind::Definition,
                                     false)
    {
    }
};
class PeekDefinitionAction final : public SymbolNavigationActionBase
{
public:
    PeekDefinitionAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.peekDefinition"), QStringLiteral("Peek Definition"),
                                     SymbolNavigationKind::Definition, true)
    {
    }
};

// DeclarationAction 两变体（:401/:440）。
class GoToDeclarationAction final : public SymbolNavigationActionBase
{
public:
    GoToDeclarationAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.revealDeclaration"),
                                     QStringLiteral("Go to Declaration"), SymbolNavigationKind::Declaration, false)
    {
    }
};
class PeekDeclarationAction final : public SymbolNavigationActionBase
{
public:
    PeekDeclarationAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.peekDeclaration"),
                                     QStringLiteral("Peek Declaration"), SymbolNavigationKind::Declaration, true)
    {
    }
};

// TypeDefinitionAction 两变体（:488/:523）。
class GoToTypeDefinitionAction final : public SymbolNavigationActionBase
{
public:
    GoToTypeDefinitionAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.goToTypeDefinition"),
                                     QStringLiteral("Go to Type Definition"), SymbolNavigationKind::TypeDefinition,
                                     false)
    {
    }
};
class PeekTypeDefinitionAction final : public SymbolNavigationActionBase
{
public:
    PeekTypeDefinitionAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.peekTypeDefinition"),
                                     QStringLiteral("Peek Type Definition"), SymbolNavigationKind::TypeDefinition, true)
    {
    }
};

// ImplementationAction 两变体（:574/:609）。
class GoToImplementationAction final : public SymbolNavigationActionBase
{
public:
    GoToImplementationAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.goToImplementation"),
                                     QStringLiteral("Go to Implementations"), SymbolNavigationKind::Implementation,
                                     false)
    {
    }
};
class PeekImplementationAction final : public SymbolNavigationActionBase
{
public:
    PeekImplementationAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.peekImplementation"),
                                     QStringLiteral("Peek Implementations"), SymbolNavigationKind::Implementation, true)
    {
    }
};

// ReferencesAction 两变体（:661/:702）——基准 ReferencesAction 强制 peek。
class GoToReferencesAction final : public SymbolNavigationActionBase
{
public:
    GoToReferencesAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.goToReferences"), QStringLiteral("Go to References"),
                                     SymbolNavigationKind::References, true)
    {
    }
};
class PeekReferencesAction final : public SymbolNavigationActionBase
{
public:
    PeekReferencesAction()
        : SymbolNavigationActionBase(QStringLiteral("editor.action.referenceSearch.trigger"),
                                     QStringLiteral("Peek References"), SymbolNavigationKind::References, true)
    {
    }
};

// 对位 :154-183 symbolNavigation.ts 两个命令（editor.gotoNextSymbolFromResult / .cancel）。
class GotoNextSymbolFromResultCommand final : public EditorCommand
{
public:
    GotoNextSymbolFromResultCommand()
        : EditorCommand(ICommandOptions{QStringLiteral("editor.gotoNextSymbolFromResult"), std::function<bool()>(),
                                        QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &) override
    {
        if (!SymbolNavigationService::instance().hasSymbols())
            return QVariant();
        return SymbolNavigationService::instance().revealNext(editor);
    }
};

class GotoNextSymbolFromResultCancelCommand final : public EditorCommand
{
public:
    GotoNextSymbolFromResultCancelCommand()
        : EditorCommand(ICommandOptions{QStringLiteral("editor.gotoNextSymbolFromResult.cancel"),
                                        std::function<bool()>(), QVariantMap(), QList<ICommandMenuOptions>()})
    {
    }
    QVariant runEditorCommand(const instantiation::ServicesAccessor &, ScintillaEditorWidget *,
                              const QVariantMap &) override
    {
        SymbolNavigationService::instance().reset();
        return QVariant();
    }
};

struct GoToCommandsRegistrar
{
    GoToCommandsRegistrar()
    {
        static GoToDefinitionAction goToDefinition;
        static RevealDefinitionAsideAction revealAside;
        static PeekDefinitionAction peekDefinition;
        static GoToDeclarationAction goToDeclaration;
        static PeekDeclarationAction peekDeclaration;
        static GoToTypeDefinitionAction goToTypeDefinition;
        static PeekTypeDefinitionAction peekTypeDefinition;
        static GoToImplementationAction goToImplementation;
        static PeekImplementationAction peekImplementation;
        static GoToReferencesAction goToReferences;
        static PeekReferencesAction peekReferences;
        registerEditorAction(&goToDefinition);
        registerEditorAction(&revealAside); // 载体差异 1：aside 同 goto 语义（单编辑器）
        registerEditorAction(&peekDefinition);
        registerEditorAction(&goToDeclaration);
        registerEditorAction(&peekDeclaration);
        registerEditorAction(&goToTypeDefinition);
        registerEditorAction(&peekTypeDefinition);
        registerEditorAction(&goToImplementation);
        registerEditorAction(&peekImplementation);
        registerEditorAction(&goToReferences);
        registerEditorAction(&peekReferences);
        registerEditorCommand(new GotoNextSymbolFromResultCommand());
        registerEditorCommand(new GotoNextSymbolFromResultCancelCommand());
        // 对位 :415（referencesController.ts :330）registerEditorContribution(..., Lazy)。
        registerEditorContribution(
            QString::fromUtf8(ReferencesController::ID),
            [](ScintillaEditorWidget *editor) -> IEditorContribution * { return new ReferencesController(editor); },
            EditorContributionInstantiation::Lazy);
        // 对位 :735-840 registerAction2 四命令（载体差异 2：QVariantMap args）。
        auto &commands = nextpilot::plotscope::commands::commandsRegistry();
        // 'editor.action.goToLocation'（:743）→ 不承载独立命令：基准中该 id 只是
        // GenericGoToLocationAction 的类 id（无 CommandsRegistry 注册），其 run 面
        // 由 'editor.action.goToLocations' 命令承载（PM 对位修正：原自造"定位
        // lineNumber/column"命令删除）。
        // 'editor.action.peekLocations'（:808-830）：goToLocations 的 openInPeek=true
        // 薄封装（转发语义，显式 locations 入参）。
        commands.registerCommand(QStringLiteral("editor.action.peekLocations"),
                                 [](const QVariantMap &args) -> QVariant {
                                     QVariantMap fwd = args;
                                     fwd.insert(QStringLiteral("openInPeek"), true); // 对位 :829 第 7 参 true。
                                     return nextpilot::plotscope::commands::commandsRegistry().executeById(
                                         QStringLiteral("editor.action.goToLocations"), fwd);
                                 });
        // 'editor.action.goToLocations'（:770-806）：显式位置集命令——对位
        // GenericGoToLocationAction（:735）run 双分支：openInPeek → peek 面板；
        // 否则首目标 moveToLocation。args：uri/position{lineNumber,column}/locations/
        // multiple/noResultsMessage/openInPeek（载体差异 4：uri 不承载（单编辑器聚焦面）、
        // multiple/noResultsMessage 随呈现面 gap 登记；locations 单文档承载）。
        commands.registerCommand(QStringLiteral("editor.action.goToLocations"),
                                 [](const QVariantMap &args) -> QVariant {
                                     auto *editor = EditorCommand::resolveFocusedEditor();
                                     if (!editor || !editor->hasModel())
                                         return QVariant();
                                     // 对位 :792-793：setPosition + revealPositionInCenterIfOutsideViewport。
                                     const int line1 = args.value(QStringLiteral("lineNumber"), 1).toInt();
                                     const int column1 = args.value(QStringLiteral("column"), 1).toInt();
                                     editor->send(SCI_SETCURRENTPOS, editor->positionFromLineColumn(line1, column1));
                                     editor->revealPosition(line1, column1);
                                     // 对位 :796-805：locations → GenericGoToLocationAction（references 直填）。
                                     QList<LocationLink> links;
                                     const QVariantList locs = args.value(QStringLiteral("locations")).toList();
                                     for (const QVariant &v : locs)
                                     {
                                         const QVariantMap loc = v.toMap();
                                         LocationLink link;
                                         link.uri = loc.value(QStringLiteral("uri")).toString();
                                         const int ln = loc.value(QStringLiteral("lineNumber"), 1).toInt();
                                         const int cl = loc.value(QStringLiteral("column"), 1).toInt();
                                         link.range = Range{ln, cl, ln, cl};
                                         link.targetSelectionRange = link.range;
                                         link.hasTargetSelectionRange = true;
                                         links.append(link);
                                     }
                                     if (links.isEmpty())
                                         return QVariant(); // 对位 noResultsMessage 早退面（呈现面 gap 登记）。
                                     if (args.value(QStringLiteral("openInPeek"), false).toBool())
                                         openReferenceWidget(editor, links);
                                     else
                                         moveToLocation(editor, links); // 对位 goto 分支首目标。
                                     return QVariant();
                                 });
        // 'editor.action.findReferences'（:834）。
        commands.registerCommand(
            QStringLiteral("editor.action.findReferences"), [](const QVariantMap &args) -> QVariant {
                auto *editor = EditorCommand::resolveFocusedEditor();
                if (!editor || !editor->hasModel())
                    return QVariant();
                Q_UNUSED(args);
                const QList<LocationLink> links =
                    getReferencesAtPosition(editor, editor->currentLine(), editor->currentColumn());
                openReferenceWidget(editor, sortedAndDeduped(links), QStringLiteral("References"));
                return QVariant();
            });
        // 对位 goToSymbol.ts :120-160 _executeDefinitionProvider / _executeTypeDefinitionProvider
        // / _executeImplementationProvider / _executeReferenceProvider 四 API 命令
        // （载体差异 2：QVariantMap {uri, lineNumber, column}，uri 不匹配返回空）。
        struct ExecuteProvider
        {
            static QVariant run(ScintillaEditorWidget *editor, const QVariantMap &args, SymbolNavigationKind kind)
            {
                if (!editor || !editor->hasModel())
                    return QVariant();
                const QString uri = args.value(QStringLiteral("uri")).toString();
                if (!uri.isEmpty() && uri != editor->modelUri())
                    return QVariant();
                const int line1 = args.value(QStringLiteral("lineNumber"), editor->currentLine()).toInt();
                const int column1 = args.value(QStringLiteral("column"), editor->currentColumn()).toInt();
                QList<LocationLink> links;
                switch (kind)
                {
                    case SymbolNavigationKind::Definition:
                        links = getDefinitionsAtPosition(editor, line1, column1);
                        break;
                    case SymbolNavigationKind::TypeDefinition:
                        links = getTypeDefinitionsAtPosition(editor, line1, column1);
                        break;
                    case SymbolNavigationKind::Implementation:
                        links = getImplementationsAtPosition(editor, line1, column1);
                        break;
                    case SymbolNavigationKind::References:
                        links = getReferencesAtPosition(editor, line1, column1);
                        break;
                }
                return static_cast<int>(sortedAndDeduped(links).size()); // 基准返回 LocationLink[]
            }
        };
        commands.registerCommand(QStringLiteral("_executeDefinitionProvider"), [](const QVariantMap &args) -> QVariant {
            return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args, SymbolNavigationKind::Definition);
        });
        commands.registerCommand(QStringLiteral("_executeTypeDefinitionProvider"),
                                 [](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 SymbolNavigationKind::TypeDefinition);
                                 });
        commands.registerCommand(QStringLiteral("_executeImplementationProvider"),
                                 [](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 SymbolNavigationKind::Implementation);
                                 });
        commands.registerCommand(QStringLiteral("_executeReferenceProvider"), [](const QVariantMap &args) -> QVariant {
            return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args, SymbolNavigationKind::References);
        });
        // 对位 :130-160 _execute*_recursive 变体（载体：recursive 参数在 collectLinks 不承载
        // ——registry 无递归链面，语义登记 gap，同 goToSymbol.h 差异条目）。
        commands.registerCommand(QStringLiteral("_executeDefinitionProvider_recursive"),
                                 [](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 SymbolNavigationKind::Definition);
                                 });
        commands.registerCommand(QStringLiteral("_executeTypeDefinitionProvider_recursive"),
                                 [](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 SymbolNavigationKind::TypeDefinition);
                                 });
        commands.registerCommand(QStringLiteral("_executeImplementationProvider_recursive"),
                                 [](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 SymbolNavigationKind::Implementation);
                                 });
        commands.registerCommand(QStringLiteral("_executeReferenceProvider_recursive"),
                                 [](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 SymbolNavigationKind::References);
                                 });
    }
};

const GoToCommandsRegistrar s_goToCommandsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
