#include "editor/contrib/gotoSymbol/browser/goToCommands.h"

#include "editor/browser/editorExtensions.h"
#include "platform/commands/common/commands.h"

#include "editor/contrib/gotoSymbol/browser/goToSymbol.h"
#include "editor/contrib/gotoSymbol/browser/peek/referencesController.h"
#include "editor/contrib/gotoSymbol/browser/referencesModel.h"
#include "editor/contrib/gotoSymbol/browser/symbolNavigation.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

bool SymbolNavigationAnchor::is(const QVariant &thing)
{
    // 对位 :58-71：QVariant 需为 map，含合法 position{lineNumber,column} 与 model 形态。
    if (!thing.canConvert<QVariantMap>())
        return false;
    const QVariantMap map = thing.toMap();
    const QVariantMap pos = map.value(QStringLiteral("position")).toMap();
    return !pos.isEmpty() && pos.contains(QStringLiteral("lineNumber")) && pos.contains(QStringLiteral("column")) &&
           map.contains(QStringLiteral("model"));
}

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位 :196 _openReference（goto 分支首目标）：selectionRange 落位 + reveal。
void moveToLocation(ScintillaEditorWidget *editor, const QList<LocationLink> &links)
{
    if (links.isEmpty())
        return;
    const LocationLink &link = links.first();
    const Range &sel = link.hasTargetSelectionRange ? link.targetSelectionRange : link.range;
    editor->send(SCI_SETCURRENTPOS, editor->positionFromLineColumn(sel.startLineNumber, sel.startColumn));
    editor->revealPosition(sel.startLineNumber, sel.startColumn);
}

// 对位 :230 _openInPeek → ReferencesController.toggleWidget（peek 分支）。
void openReferenceWidget(ScintillaEditorWidget *editor, const QList<LocationLink> &links,
                         const QString &title = QString())
{
    ReferencesController *controller = ReferencesController::get(editor);
    if (!controller)
        return;
    ReferencesModel model(links, title);
    controller->toggleWidget(model);
}

// 对位 :201-210 goto 分支 'goto' 记账：SymbolNavigationService.put(next)。
void putSymbolNavigation(const QList<LocationLink> &links)
{
    if (links.isEmpty())
        return;
    ReferencesModel first({links.first()}, QString());
    SymbolNavigationService::instance().put(first);
}

} // namespace

// ---- 对位 :75-250 SymbolNavigationAction（模板方法） ----

SymbolNavigationAction::SymbolNavigationAction(const SymbolNavigationActionConfig &config, const IActionOptions &opts)
    : EditorAction(opts), m_configuration(config)
{
}

QVariant SymbolNavigationAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                     const QVariantMap &)
{
    if (!editor->hasModel())
        return QVariant();
    // 对位 :117-121：anchor = 光标位。
    const int line1 = editor->currentLine();
    const int column1 = editor->currentColumn();
    // 对位 :127 _getLocationModel。
    const QList<LocationLink> links = _getLocationModel(editor, line1, column1);
    if (links.isEmpty())
    {
        // 对位 :141-146：无结果 → MessageController.showMessage（载体差异 5：
        // MessageController 不在仓，消息文本面承载、呈现调用点未实现）。
        return QVariant();
    }
    // 对位 :124-140 altAction 链（载体差异 4：alternativeXxxCommand 配置键未实现
    // → _getAlternativeCommand 返回空 → 链不触发，语义登记"未实现待补"）。
    // 对位 :174 _onResult：goto/peek 双分支。
    _onResult(editor, links);
    return QVariant();
}

void SymbolNavigationAction::_onResult(ScintillaEditorWidget *editor, const QList<LocationLink> &links)
{
    // 对位 :174-201 _onResult：gotoLocation = _getGoToPreference（载体差异 4：
    // editor.getOption(gotoLocation).multipleXxx 配置键未实现 → 缺省回落基准
    // 默认值 'peek'，editorOptions.ts:2252）；openInPeek 或（'peek' 且 >1 目标）
    // → peek；否则首目标跳转（'gotoAndPeek' 且 >1 再 peek；'goto' → put）。
    const QString gotoLocation = _getGoToPreference(editor);
    const int referenceCount = links.size();
    if (!(m_configuration.openInPeek || (gotoLocation == QStringLiteral("peek") && referenceCount > 1)))
    {
        // 对位 :209-215 goto 分支：next = firstReference → _openReference
        // （载体差异 3：单编辑器直跳，跨文件 openCodeEditor 面未实现）。
        moveToLocation(editor, links);
        // 对位 :216-220：gotoAndPeek 且 >1 目标 → 跳转后再开 peek。
        const bool peek = referenceCount > 1 && gotoLocation == QStringLiteral("gotoAndPeek");
        if (peek)
            _openInPeek(editor, links);
        // 对位 :229-233：'goto' → symbolNavService.put(next)（put 面载体：
        // ReferencesModel 记账；peek 分支基准不 put）。
        if (gotoLocation == QStringLiteral("goto"))
            putSymbolNavigation(links);
        return;
    }
    // 对位 :176-179 peek 分支。
    _openInPeek(editor, links);
}

void SymbolNavigationAction::_openInPeek(ScintillaEditorWidget *editor, const QList<LocationLink> &links) const
{
    openReferenceWidget(editor, links);
}

// ---- 对位 :253-840 五类动作（子类链按基准：DefinitionAction/…/ReferencesAction） ----

namespace {

// 对位 :253 DefinitionAction。
class DefinitionAction : public SymbolNavigationAction
{
public:
    using SymbolNavigationAction::SymbolNavigationAction;

protected:
    QList<LocationLink> _getLocationModel(ScintillaEditorWidget *editor, int line1, int column1) override
    {
        return getDefinitionsAtPosition(editor, line1, column1);
    }
    QString _getNoResultFoundMessage(const QString &word) const override
    {
        // 对位 :259-263。
        return word.isEmpty() ? QStringLiteral("No definition found")
                              : QStringLiteral("No definition found for '%1'").arg(word);
    }
    QString _getAlternativeCommand(ScintillaEditorWidget *) const override
    {
        // 对位 :265-267 alternativeDefinitionCommand（载体差异 4：配置键未实现）。
        return QString();
    }
    QString _getGoToPreference(ScintillaEditorWidget *) const override
    {
        // 对位 :269-271 multipleDefinitions（载体差异 4：缺省回落 'peek'）。
        return QStringLiteral("peek");
    }
};

// 对位 :380 DeclarationAction。
class DeclarationAction : public SymbolNavigationAction
{
public:
    using SymbolNavigationAction::SymbolNavigationAction;

protected:
    QList<LocationLink> _getLocationModel(ScintillaEditorWidget *editor, int line1, int column1) override
    {
        return getDeclarationsAtPosition(editor, line1, column1);
    }
    QString _getNoResultFoundMessage(const QString &word) const override
    {
        // 对位 :386-390。
        return word.isEmpty() ? QStringLiteral("No declaration found")
                              : QStringLiteral("No declaration found for '%1'").arg(word);
    }
    QString _getAlternativeCommand(ScintillaEditorWidget *) const override
    {
        return QString(); // 对位 :392 alternativeDeclarationCommand（载体差异 4）。
    }
    QString _getGoToPreference(ScintillaEditorWidget *) const override
    {
        return QStringLiteral("peek"); // 对位 :396-398 multipleDefinitions 载体差异 4。
    }
};

// 对位 :467 TypeDefinitionAction。
class TypeDefinitionAction : public SymbolNavigationAction
{
public:
    using SymbolNavigationAction::SymbolNavigationAction;

protected:
    QList<LocationLink> _getLocationModel(ScintillaEditorWidget *editor, int line1, int column1) override
    {
        return getTypeDefinitionsAtPosition(editor, line1, column1);
    }
    QString _getNoResultFoundMessage(const QString &word) const override
    {
        // 对位 :473-477。
        return word.isEmpty() ? QStringLiteral("No type definition found")
                              : QStringLiteral("No type definition found for '%1'").arg(word);
    }
    QString _getAlternativeCommand(ScintillaEditorWidget *) const override
    {
        return QString(); // 对位 :479（载体差异 4）。
    }
    QString _getGoToPreference(ScintillaEditorWidget *) const override
    {
        return QStringLiteral("peek"); // 对位 :483-485（载体差异 4）。
    }
};

// 对位 :553 ImplementationAction。
class ImplementationAction : public SymbolNavigationAction
{
public:
    using SymbolNavigationAction::SymbolNavigationAction;

protected:
    QList<LocationLink> _getLocationModel(ScintillaEditorWidget *editor, int line1, int column1) override
    {
        return getImplementationsAtPosition(editor, line1, column1);
    }
    QString _getNoResultFoundMessage(const QString &word) const override
    {
        // 对位 :559-563。
        return word.isEmpty() ? QStringLiteral("No implementation found")
                              : QStringLiteral("No implementation found for '%1'").arg(word);
    }
    QString _getAlternativeCommand(ScintillaEditorWidget *) const override
    {
        return QString(); // 对位 :565（载体差异 4）。
    }
    QString _getGoToPreference(ScintillaEditorWidget *) const override
    {
        return QStringLiteral("peek"); // 对位 :569-571（载体差异 4）。
    }
};

// 对位 :644 abstract ReferencesAction extends SymbolNavigationAction。
class ReferencesAction : public SymbolNavigationAction
{
public:
    using SymbolNavigationAction::SymbolNavigationAction;

protected:
    QString _getNoResultFoundMessage(const QString &word) const override
    {
        // 对位 :646-650。
        return word.isEmpty() ? QStringLiteral("No references found")
                              : QStringLiteral("No references found for '%1'").arg(word);
    }
    QString _getAlternativeCommand(ScintillaEditorWidget *) const override
    {
        return QString(); // 对位 :652-654 alternativeReferenceCommand（载体差异 4）。
    }
    QString _getGoToPreference(ScintillaEditorWidget *) const override
    {
        return QStringLiteral("peek"); // 对位 :656-658 multipleReferences（载体差异 4）。
    }
};

// registerAction2 十一动作品种（id/label/configuration 逐字，:274-740）。

class GoToDefinitionAction final : public DefinitionAction
{
public:
    GoToDefinitionAction()
        : DefinitionAction({false, false, false},
                           {QStringLiteral("editor.action.revealDefinition"), QStringLiteral("Go to Definition")})
    {
    }
};
class OpenDefinitionToSideAction final : public DefinitionAction
{
public:
    OpenDefinitionToSideAction()
        : DefinitionAction({true, false, false}, {QStringLiteral("editor.action.revealDefinitionAside"),
                                                  QStringLiteral("Open Definition in Side Editor")})
    {
        // 载体差异 1：aside 分栏面未实现 → 同 goto 语义（单编辑器）。
    }
};
class PeekDefinitionAction final : public DefinitionAction
{
public:
    PeekDefinitionAction()
        : DefinitionAction({false, true, false},
                           {QStringLiteral("editor.action.peekDefinition"), QStringLiteral("Peek Definition")})
    {
    }
};

class GoToDeclarationAction final : public DeclarationAction
{
public:
    GoToDeclarationAction()
        : DeclarationAction({false, false, false},
                            {QStringLiteral("editor.action.revealDeclaration"), QStringLiteral("Go to Declaration")})
    {
    }
};
class PeekDeclarationAction final : public DeclarationAction
{
public:
    PeekDeclarationAction()
        : DeclarationAction({false, true, false},
                            {QStringLiteral("editor.action.peekDeclaration"), QStringLiteral("Peek Declaration")})
    {
    }
};

class GoToTypeDefinitionAction final : public TypeDefinitionAction
{
public:
    GoToTypeDefinitionAction()
        : TypeDefinitionAction({false, false, false}, {QStringLiteral("editor.action.goToTypeDefinition"),
                                                       QStringLiteral("Go to Type Definition")})
    {
    }
};
class PeekTypeDefinitionAction final : public TypeDefinitionAction
{
public:
    PeekTypeDefinitionAction()
        : TypeDefinitionAction({false, true, false}, {QStringLiteral("editor.action.peekTypeDefinition"),
                                                      QStringLiteral("Peek Type Definition")})
    {
    }
};

class GoToImplementationAction final : public ImplementationAction
{
public:
    GoToImplementationAction()
        : ImplementationAction({false, false, false}, {QStringLiteral("editor.action.goToImplementation"),
                                                       QStringLiteral("Go to Implementations")})
    {
    }
};
class PeekImplementationAction final : public ImplementationAction
{
public:
    PeekImplementationAction()
        : ImplementationAction({false, true, false}, {QStringLiteral("editor.action.peekImplementation"),
                                                      QStringLiteral("Peek Implementations")})
    {
    }
};

class GoToReferencesAction final : public ReferencesAction
{
public:
    GoToReferencesAction()
        : ReferencesAction({false, false, false},
                           {QStringLiteral("editor.action.goToReferences"), QStringLiteral("Go to References")})
    {
    }

protected:
    QList<LocationLink> _getLocationModel(ScintillaEditorWidget *editor, int line1, int column1) override
    {
        // 对位 :710-712 _getLocationModel → getReferencesAtPosition。
        return getReferencesAtPosition(editor, line1, column1);
    }
};
class PeekReferencesAction final : public ReferencesAction
{
public:
    PeekReferencesAction()
        : ReferencesAction({false, true, false},
                           {QStringLiteral("editor.action.referenceSearch.trigger"), QStringLiteral("Peek References")})
    {
    }

protected:
    QList<LocationLink> _getLocationModel(ScintillaEditorWidget *editor, int line1, int column1) override
    {
        // 对位 :748-750 _getLocationModel → getReferencesAtPosition。
        return getReferencesAtPosition(editor, line1, column1);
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
        static OpenDefinitionToSideAction revealAside; // 载体差异 1：aside 同 goto 语义。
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
        registerEditorAction(&revealAside);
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
        auto &commands = nextpilot::plotscope::commands::commandsRegistry();
        // 'editor.action.goToLocations'（:770-806）：resource + position + locations
        // （Location[]/LocationLink[]）+ multiple + noResultsMessage（+handler 第 7 参
        // openInPeek）→ 匿名 GenericGoToLocationAction 子类（noResultsMessage 覆盖面）。
        commands.registerCommand(
            QStringLiteral("editor.action.goToLocations"), [](const QVariantMap &args) -> QVariant {
                auto *editor = EditorCommand::resolveFocusedEditor();
                if (!editor || !editor->hasModel())
                    return QVariant();
                // 对位 :789-793 assertType(uri/position/references)。
                const QString resource = args.value(QStringLiteral("uri")).toString();
                if (resource.isEmpty())
                    return QVariant(); // 对位 assertType(URI.isUri(resource)) 早退面。
                const QVariantMap position = args.value(QStringLiteral("position")).toMap();
                if (position.isEmpty())
                    return QVariant(); // 对位 assertType(Position.isIPosition)。
                const QVariantList locs = args.value(QStringLiteral("locations")).toList();
                // 对位 :790 assertType(Array.isArray(references))。
                if (!args.value(QStringLiteral("locations")).canConvert<QVariantList>())
                    return QVariant();
                const int line1 = position.value(QStringLiteral("lineNumber"), 1).toInt();
                const int column1 = position.value(QStringLiteral("column"), 1).toInt();
                // 对位 :792-793 setPosition + revealPositionInCenterIfOutsideViewport。
                editor->send(SCI_SETCURRENTPOS, editor->positionFromLineColumn(line1, column1));
                editor->revealPosition(line1, column1);
                // 对位 :796-805 locations → GenericGoToLocationAction.run：
                // Location {uri, range} / LocationLink {targetUri, targetRange}。
                QList<LocationLink> links;
                for (const QVariant &v : locs)
                {
                    const QVariantMap loc = v.toMap();
                    LocationLink link;
                    link.uri = loc.contains(QStringLiteral("targetUri"))
                                   ? loc.value(QStringLiteral("targetUri")).toString()
                                   : loc.value(QStringLiteral("uri")).toString();
                    const QVariantMap range = loc.contains(QStringLiteral("targetRange"))
                                                  ? loc.value(QStringLiteral("targetRange")).toMap()
                                                  : loc.value(QStringLiteral("range")).toMap();
                    link.range = Range{range.value(QStringLiteral("startLineNumber"), 1).toInt(),
                                       range.value(QStringLiteral("startColumn"), 1).toInt(),
                                       range.value(QStringLiteral("endLineNumber"), 1).toInt(),
                                       range.value(QStringLiteral("endColumn"), 1).toInt()};
                    const QVariantMap sel = loc.value(QStringLiteral("targetSelectionRange")).toMap();
                    link.hasTargetSelectionRange = !sel.isEmpty();
                    link.targetSelectionRange = link.hasTargetSelectionRange
                                                    ? Range{sel.value(QStringLiteral("startLineNumber"), 1).toInt(),
                                                            sel.value(QStringLiteral("startColumn"), 1).toInt(),
                                                            sel.value(QStringLiteral("endLineNumber"), 1).toInt(),
                                                            sel.value(QStringLiteral("endColumn"), 1).toInt()}
                                                    : link.range;
                    links.append(link);
                }
                // 对位 :797-805 匿名子类 { _getNoResultFoundMessage →
                // noResultsMessage || super } + configuration.openInPeek
                // = Boolean(openInPeek) + _gotoMultipleBehaviour = multiple。
                const QString multiple = args.value(QStringLiteral("multiple")).toString();
                const bool openInPeek = args.value(QStringLiteral("openInPeek"), false).toBool();
                const QString noResultsMessage = args.value(QStringLiteral("noResultsMessage")).toString();
                const SymbolNavigationActionConfig config{false, openInPeek, !noResultsMessage.isEmpty()};
                struct NoResultsOverride final : GenericGoToLocationAction
                {
                    QString msg;
                    NoResultsOverride(const SymbolNavigationActionConfig &c, const QList<LocationLink> &r,
                                      const QString &m, const QString &mult)
                        : GenericGoToLocationAction(c, r, mult), msg(m)
                    {
                    }
                    QString _getNoResultFoundMessage(const QString &word) const override
                    {
                        // 对位 :798-800：noResultsMessage || super._getNoResultFoundMessage。
                        return msg.isEmpty() ? GenericGoToLocationAction::_getNoResultFoundMessage(word) : msg;
                    }
                } action(config, links, noResultsMessage, multiple);
                action.run(instantiation::ServicesAccessor(), editor, QVariantMap());
                return QVariant();
            });
        // 'editor.action.peekLocations'（:808-830）：goToLocations 的 openInPeek=true
        // 薄封装（executeCommand 转发同 args，:829 第 7 参 true）。
        commands.registerCommand(QStringLiteral("editor.action.peekLocations"),
                                 [](const QVariantMap &args) -> QVariant {
                                     QVariantMap fwd = args;
                                     fwd.insert(QStringLiteral("openInPeek"), true);
                                     return nextpilot::plotscope::commands::commandsRegistry().executeById(
                                         QStringLiteral("editor.action.goToLocations"), fwd);
                                 });
        // 'editor.action.findReferences'（:834-855）：handler(resource, position)——
        // args {uri, position{lineNumber,column}} 契约驱动（对位 :836-837 assertType；
        // openCodeEditor 面未实现 → 同文档承载，uri 不匹配早退），ReferencesModel(
        // 'References') → toggleWidget（基准 :852 range = position 零宽区间承载在
        // model 面之外，呈现一致）。
        commands.registerCommand(
            QStringLiteral("editor.action.findReferences"), [](const QVariantMap &args) -> QVariant {
                auto *editor = EditorCommand::resolveFocusedEditor();
                if (!editor || !editor->hasModel())
                    return QVariant();
                const QString resource = args.value(QStringLiteral("uri")).toString();
                if (!resource.isEmpty() && resource != editor->modelUri())
                    return QVariant(); // 对位 openCodeEditor({resource}) 同文档承载。
                const QVariantMap position = args.value(QStringLiteral("position")).toMap();
                const int line1 = position.value(QStringLiteral("lineNumber"), editor->currentLine()).toInt();
                const int column1 = position.value(QStringLiteral("column"), editor->currentColumn()).toInt();
                const QList<LocationLink> links = sortedAndDeduped(getReferencesAtPosition(editor, line1, column1));
                ReferencesController *controller = ReferencesController::get(editor);
                if (!controller)
                    return QVariant();
                ReferencesModel model(links, QStringLiteral("References"));
                controller->toggleWidget(model);
                return QVariant();
            });
        // 对位 :859 registerCommandAlias('editor.action.showReferences',
        // 'editor.action.peekLocations')（CommandsRegistry 别名面承载）。
        commands.registerCommandAlias(QStringLiteral("editor.action.showReferences"),
                                      QStringLiteral("editor.action.peekLocations"));
        // 对位 :310 registerCommandAlias('editor.action.goToDeclaration',
        // GoToDefinitionAction.id)。
        commands.registerCommandAlias(QStringLiteral("editor.action.goToDeclaration"),
                                      QStringLiteral("editor.action.revealDefinition"));
        // 对位 :339 registerCommandAlias('editor.action.openDeclarationToTheSide',
        // OpenDefinitionToSideAction.id)。
        commands.registerCommandAlias(QStringLiteral("editor.action.openDeclarationToTheSide"),
                                      QStringLiteral("editor.action.revealDefinitionAside"));
        // 对位 :372 registerCommandAlias('editor.action.previewDeclaration',
        // PeekDefinitionAction.id)。
        commands.registerCommandAlias(QStringLiteral("editor.action.previewDeclaration"),
                                      QStringLiteral("editor.action.peekDefinition"));
        // 对位 goToSymbol.ts :92-99 _sortedAndDeduped：ReferencesModel 去重面 →
        // model.references.map(ref => ref.link)——返回 LocationLink 序列化数组
        // （Location JSON 形状 {uri, range{startLineNumber,...}}）。
        using Collector = std::function<QList<LocationLink>(ScintillaEditorWidget *, int, int)>;
        struct ExecuteProvider
        {
            static QVariant run(ScintillaEditorWidget *editor, const QVariantMap &args, const Collector &collect)
            {
                if (!editor || !editor->hasModel())
                    return QVariant();
                const QString uri = args.value(QStringLiteral("uri")).toString();
                if (!uri.isEmpty() && uri != editor->modelUri())
                    return QVariant();
                // 对位 registerModelAndPositionCommand（editorExtensions.ts :498-510）：
                // args = (resource, position)，position 为嵌套 {lineNumber, column}。
                const QVariantMap position = args.value(QStringLiteral("position")).toMap();
                const int line1 = position.value(QStringLiteral("lineNumber"), editor->currentLine()).toInt();
                const int column1 = position.value(QStringLiteral("column"), editor->currentColumn()).toInt();
                const QList<LocationLink> links = sortedAndDeduped(collect(editor, line1, column1));
                QVariantList out;
                out.reserve(links.size());
                for (const LocationLink &link : links)
                {
                    QVariantMap loc;
                    loc.insert(QStringLiteral("uri"), link.uri);
                    QVariantMap range;
                    range.insert(QStringLiteral("startLineNumber"), link.range.startLineNumber);
                    range.insert(QStringLiteral("startColumn"), link.range.startColumn);
                    range.insert(QStringLiteral("endLineNumber"), link.range.endLineNumber);
                    range.insert(QStringLiteral("endColumn"), link.range.endColumn);
                    loc.insert(QStringLiteral("range"), range);
                    out.append(loc);
                }
                return out;
            }
        };
        // 基准 :101-160：各 _execute 命令的 provider 标志面（recursive 第二参差异）。
        const Collector definitions = [](ScintillaEditorWidget *e, int l, int c) {
            return getDefinitionsAtPosition(e, l, c, false);
        };
        const Collector definitionsRecursive = [](ScintillaEditorWidget *e, int l, int c) {
            return getDefinitionsAtPosition(e, l, c, true);
        };
        const Collector typeDefinitions = [](ScintillaEditorWidget *e, int l, int c) {
            return getTypeDefinitionsAtPosition(e, l, c, false);
        };
        const Collector typeDefinitionsRecursive = [](ScintillaEditorWidget *e, int l, int c) {
            return getTypeDefinitionsAtPosition(e, l, c, true);
        };
        const Collector declarations = [](ScintillaEditorWidget *e, int l, int c) {
            return getDeclarationsAtPosition(e, l, c, false);
        };
        const Collector declarationsRecursive = [](ScintillaEditorWidget *e, int l, int c) {
            return getDeclarationsAtPosition(e, l, c, true);
        };
        const Collector implementations = [](ScintillaEditorWidget *e, int l, int c) {
            return getImplementationsAtPosition(e, l, c, false);
        };
        const Collector implementationsRecursive = [](ScintillaEditorWidget *e, int l, int c) {
            return getImplementationsAtPosition(e, l, c, true);
        };
        const Collector references = [](ScintillaEditorWidget *e, int l, int c) {
            return getReferencesAtPosition(e, l, c, false, false);
        };
        const Collector referencesRecursive = [](ScintillaEditorWidget *e, int l, int c) {
            return getReferencesAtPosition(e, l, c, false, true);
        };
        commands.registerCommand(
            QStringLiteral("_executeDefinitionProvider"), [definitions](const QVariantMap &args) -> QVariant {
                return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args, definitions);
            });
        // 对位 goToSymbol.ts :106-109 _executeDefinitionProvider_recursive（recursive=true）。
        commands.registerCommand(QStringLiteral("_executeDefinitionProvider_recursive"),
                                 [definitionsRecursive](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 definitionsRecursive);
                                 });
        commands.registerCommand(
            QStringLiteral("_executeTypeDefinitionProvider"), [typeDefinitions](const QVariantMap &args) -> QVariant {
                return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args, typeDefinitions);
            });
        commands.registerCommand(QStringLiteral("_executeTypeDefinitionProvider_recursive"),
                                 [typeDefinitionsRecursive](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 typeDefinitionsRecursive);
                                 });
        // 对位 goToSymbol.ts :121-132 _executeDeclarationProvider(+_recursive)。
        commands.registerCommand(
            QStringLiteral("_executeDeclarationProvider"), [declarations](const QVariantMap &args) -> QVariant {
                return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args, declarations);
            });
        commands.registerCommand(QStringLiteral("_executeDeclarationProvider_recursive"),
                                 [declarationsRecursive](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 declarationsRecursive);
                                 });
        commands.registerCommand(
            QStringLiteral("_executeImplementationProvider"), [implementations](const QVariantMap &args) -> QVariant {
                return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args, implementations);
            });
        // 对位 goToSymbol.ts :157-160 _executeImplementationProvider_recursive。
        commands.registerCommand(QStringLiteral("_executeImplementationProvider_recursive"),
                                 [implementationsRecursive](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 implementationsRecursive);
                                 });
        commands.registerCommand(
            QStringLiteral("_executeReferenceProvider"), [references](const QVariantMap &args) -> QVariant {
                return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args, references);
            });
        // 对位 goToSymbol.ts :151-154 _executeReferenceProvider_recursive（recursive=true）。
        commands.registerCommand(QStringLiteral("_executeReferenceProvider_recursive"),
                                 [referencesRecursive](const QVariantMap &args) -> QVariant {
                                     return ExecuteProvider::run(EditorCommand::resolveFocusedEditor(), args,
                                                                 referencesRecursive);
                                 });
    }
};

const GoToCommandsRegistrar s_goToCommandsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

// ---- 对位 :735 GenericGoToLocationAction ----

GenericGoToLocationAction::GenericGoToLocationAction(const SymbolNavigationActionConfig &config,
                                                     const QList<LocationLink> &references,
                                                     const QString &gotoMultipleBehaviour)
    : SymbolNavigationAction(config, {QStringLiteral("editor.action.goToLocation"), QStringLiteral("Go to Any Symbol")})
      // 对位 :744 id 'editor.action.goToLocation'（类 id，无 CommandsRegistry 注册）。
      ,
      m_references(references), m_gotoMultipleBehaviour(gotoMultipleBehaviour)
{
}

QList<LocationLink> GenericGoToLocationAction::_getLocationModel(ScintillaEditorWidget *, int, int)
{
    return m_references; // 对位 :752-755：ReferencesModel(this._references)。
}

QString GenericGoToLocationAction::_getNoResultFoundMessage(const QString &word) const
{
    // 对位 :757-760 generic.noResult："No results for '{0}'"。
    return word.isEmpty() ? QStringLiteral("No results") : QStringLiteral("No results for '%1'").arg(word);
}

QString GenericGoToLocationAction::_getAlternativeCommand(ScintillaEditorWidget *) const
{
    return QString(); // 对位 :762-764 _getAlternativeCommand(): undefined。
}

QString GenericGoToLocationAction::_getGoToPreference(ScintillaEditorWidget *) const
{
    // 对位 :760-762：_gotoMultipleBehaviour ?? option.multipleReferences（载体差异 4：
    // 配置键未实现 → 缺省回落基准默认 'peek'）。
    return m_gotoMultipleBehaviour.isEmpty() ? QStringLiteral("peek") : m_gotoMultipleBehaviour;
}

} // namespace nextpilot::plotscope::editor
