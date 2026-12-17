// 语言类编辑器贡献：命令面与模型逻辑回归 —— editorState / links / linkedEditing /
// rename / parameterHints / quickAccess / gotoSymbol / codeAction / hover / suggest。
// 模式沿用 test_editor_commands（QApplication 静态实例 + offscreen + TestEditor 基座）。

#include <QApplication>
#include <QMouseEvent>
#include <QTemporaryDir>
#include <QFile>
#include <QRegularExpression>

#include "doctest_compat.h"
#include "platform/commands/common/commands.h"
#include "editor/common/services/languageService.h"
#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/languages/languageProviders.h"
#include "editor/contrib/editorState/browser/editorState.h"
#include "editor/contrib/links/browser/links.h"
#include "editor/contrib/linkedEditing/browser/linkedEditing.h"
#include "editor/contrib/rename/browser/rename.h"
#include "editor/contrib/parameterHints/browser/parameterHints.h"
#include "editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h"
#include "editor/contrib/quickAccess/browser/gotoLineQuickAccess.h"
#include "editor/contrib/quickAccess/browser/gotoSymbolQuickAccess.h"
#include "editor/contrib/quickAccess/browser/commandsQuickAccess.h"
#include "editor/contrib/gotoSymbol/browser/goToSymbol.h"
#include "editor/contrib/gotoSymbol/browser/referencesModel.h"
#include "editor/contrib/gotoSymbol/browser/symbolNavigation.h"
#include "editor/contrib/gotoSymbol/browser/peek/referencesController.h"
#include "editor/contrib/codeAction/browser/codeAction.h"
#include "editor/contrib/codeAction/browser/codeActionCommands.h"
#include "editor/contrib/hover/browser/contentHoverComputer.h"
#include "editor/contrib/hover/browser/hoverActionIds.h"
#include "editor/contrib/suggest/browser/suggest.h"
#include "editor/contrib/suggest/browser/completionModel.h"
#include "editor/contrib/suggest/browser/suggestModel.h"
#include "editor/contrib/suggest/browser/suggestController.h"
#include "Scintilla.h"

namespace {

namespace scintillaeditor = nextpilot::plotscope::scintillaeditor;
namespace editor = nextpilot::plotscope::editor;
namespace workbench = nextpilot::plotscope::workbench;

QApplication *app()
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    static int _argc = 1;
    static QApplication application(_argc, _argv);
    return &application;
}

// 语言服务（仅注册 cpp 以驱动 languageId 面）。
workbench::LanguageService *c2Languages()
{
    static workbench::LanguageService *languages = [] {
        auto *service = new workbench::LanguageService();
        workbench::ILanguageContribution cpp;
        cpp.id = QStringLiteral("cpp");
        cpp.extensions = {QStringLiteral(".cpp")};
        service->registerLanguage(cpp);
        return service;
    }();
    return languages;
}

workbench::IResourceEditorInput makeRef(const QTemporaryDir &dir, const char *name, const QByteArray &content)
{
    const QString path = dir.filePath(QLatin1String(name));
    QFile f(path);
    f.open(QIODevice::WriteOnly | QIODevice::Truncate);
    f.write(content);
    f.close();
    return workbench::IResourceEditorInput{path, QStringLiteral("text/plain"), QStringLiteral("c2.cpp")};
}

QVariant runCommand(const QString &id, const QVariantMap &args = QVariantMap())
{
    return nextpilot::plotscope::commands::commandsRegistry().executeById(id, args, nullptr);
}

struct Fixture
{
    Fixture() { (void)app(); }
};

struct TestEditor : Fixture
{
    explicit TestEditor(const QByteArray &text) : ref(makeRef(dir, "c2.cpp", text))
    {
        editor.setLanguageId(QStringLiteral("cpp"));
        editor.applyModelText(text);
        editor.show();
        QApplication::processEvents();
        editor::EditorCommand::setEditorProvider(
            [this]() -> scintillaeditor::ScintillaEditorWidget * { return &editor; });
    }
    ~TestEditor() { editor::EditorCommand::setEditorProvider({}); }
    QTemporaryDir dir;
    workbench::IResourceEditorInput ref;
    scintillaeditor::ScintillaEditorWidget editor{nullptr, ref, nullptr, c2Languages()};
};

// ---- 测试 provider 集（各单元一组，测试后注销——注册表为全局单例） ----

// LocationLink 测试 provider：光标词 → 文档内“定义”锚（固定第 2 行）。
class TestDefinitionProvider final : public editor::DefinitionProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    QList<editor::LocationLink> provideDefinition(const editor::OutlineTarget &, int, int) override
    {
        editor::LocationLink link;
        link.uri = QStringLiteral("test://def");
        link.range = {2, 1, 2, 10};
        link.targetSelectionRange = link.range;
        link.hasTargetSelectionRange = true;
        return {link};
    }
};

class TestReferenceProvider final : public editor::ReferenceProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    QList<editor::LocationLink> provideReferences(const editor::OutlineTarget &, int, int,
                                                  const editor::ReferenceContext &ctx) override
    {
        QList<editor::LocationLink> out;
        editor::LocationLink decl;
        decl.uri = QStringLiteral("test://def");
        decl.range = {2, 1, 2, 10};
        if (ctx.includeDeclaration)
            out.append(decl);
        editor::LocationLink use1;
        use1.uri = QStringLiteral("test://use1");
        use1.range = {5, 3, 5, 12};
        use1.targetSelectionRange = use1.range;
        use1.hasTargetSelectionRange = true;
        editor::LocationLink use2;
        use2.uri = QStringLiteral("test://use2");
        use2.range = {9, 1, 9, 8};
        use2.targetSelectionRange = use2.range;
        use2.hasTargetSelectionRange = true;
        out.append(use1);
        out.append(use2);
        return out;
    }
};

// LinkProvider：URL 文本 → 链接。
class TestLinkProvider final : public editor::LinkProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    editor::ILinksList provideLinks(const editor::OutlineTarget &target) override
    {
        editor::ILinksList out;
        const QByteArray src = target.source;
        const int idx = src.indexOf("https://example.com");
        if (idx >= 0)
        {
            editor::ILink link;
            const int len = static_cast<int>(QByteArray("https://example.com").size());
            link.url = QStringLiteral("https://example.com");
            link.hasUrl = true;
            // 单行文档：URL 区间 = [idx+1, idx+len+1]（1 基列）。
            link.range = {1, idx + 1, 1, idx + len + 1};
            out.links.append(link);
        }
        return out;
    }
};

// RenameProvider：prepareRename 命中 → 词区间；edits = 词区间替换。
class TestRenameProvider final : public editor::RenameProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    bool prepareRename(const editor::OutlineTarget &, int, int, editor::core::IRange &range) override
    {
        range = {1, 1, 1, 4};
        return true;
    }
    QList<editor::RenameLocation> provideRenameEdits(const editor::OutlineTarget &, int, int,
                                                     const QString &newName) override
    {
        editor::RenameLocation loc;
        loc.range = {1, 1, 1, 4};
        loc.text = newName;
        return {loc};
    }
};

// SignatureHelpProvider：固定单签名。
class TestSignatureHelpProvider final : public editor::SignatureHelpProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    bool provideSignatureHelp(const editor::OutlineTarget &, int, int, const editor::SignatureHelpContext &,
                              editor::SignatureHelp &out) override
    {
        editor::SignatureInformation sig;
        sig.label = QStringLiteral("foo(int a)");
        editor::ParameterInformation p;
        p.label = QStringLiteral("int a");
        sig.parameters = {p};
        out.signatures = {sig};
        out.activeSignature = 0;
        out.activeParameter = 0;
        return true;
    }
};

// CodeActionProvider：quickfix + refactor + source.organizeImports 各一。
class TestCodeActionProvider final : public editor::CodeActionProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    QList<editor::CodeAction> provideCodeActions(const editor::OutlineTarget &, const editor::core::Range &,
                                                 const editor::CodeActionContext &) override
    {
        editor::CodeAction fix;
        fix.title = QStringLiteral("Fix it");
        fix.kind = QStringLiteral("quickfix");
        fix.hasEdit = true;
        fix.edit = {editor::TextEdit{{1, 1, 1, 1}, QStringLiteral("// fixed\n")}};
        editor::CodeAction refactor;
        refactor.title = QStringLiteral("Extract");
        refactor.kind = QStringLiteral("refactor.extract");
        editor::CodeAction organize;
        organize.title = QStringLiteral("Organize");
        organize.kind = QStringLiteral("source.organizeImports");
        return {fix, refactor, organize};
    }
};

// HoverProvider：固定内容。
class TestHoverProvider final : public editor::HoverProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    bool provideHover(const editor::OutlineTarget &, int, int, editor::Hover &out) override
    {
        out.contents = {QStringLiteral("hover doc")};
        return true;
    }
};

// CompletionItemProvider：三个词。
class TestCompletionProvider final : public editor::CompletionItemProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    editor::CompletionList provideCompletionItems(const editor::OutlineTarget &, int, int,
                                                  const editor::CompletionContext &) override
    {
        editor::CompletionList list;
        editor::CompletionItem foo;
        foo.label = QStringLiteral("foo");
        foo.kind = editor::CompletionItemKind::Function;
        editor::CompletionItem foobar;
        foobar.label = QStringLiteral("foobar");
        foobar.kind = editor::CompletionItemKind::Variable;
        editor::CompletionItem snippetItem;
        snippetItem.label = QStringLiteral("bar");
        snippetItem.kind = editor::CompletionItemKind::Snippet;
        list.suggestions = {foo, foobar, snippetItem};
        return list;
    }
};

// LinkedEditingRangeProvider：标签对（<x> ↔ </x> 简化为两词区间）。
class TestLinkedEditingProvider final : public editor::LinkedEditingRangeProvider
{
public:
    QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
    editor::LinkedEditingRanges provideLinkedEditingRanges(const editor::OutlineTarget &, int, int) override
    {
        editor::LinkedEditingRanges out;
        out.ranges = {editor::core::IRange{1, 1, 1, 4}, editor::core::IRange{2, 1, 2, 4}};
        out.wordPattern = QStringLiteral("[_a-zA-Z]\\w*");
        out.hasWordPattern = true;
        return out;
    }
};

} // namespace

TEST_CASE("editor e1-c2: editorState（对位 EditorState.validate + editor.cancelOperation 命令面）")
{
    TestEditor t("hello\nworld\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // EditorState 按 flags 捕获 + validate。
    editor::EditorState state(editor, editor::Value | editor::Selection | editor::Position);
    CHECK(state.validate(editor));

    // 内容变化后 Value flag 失效。
    editor->send(SCI_ADDTEXT, 5, reinterpret_cast<sptr_t>("added"));
    CHECK_FALSE(state.validate(editor));

    // editor.cancelOperation 命令已注册（keybindingCancellation.ts :117）。
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.cancelOperation")) != nullptr);
    runCommand(QStringLiteral("editor.cancelOperation")); // 空记账 → no-op
}

TEST_CASE("editor e1-c2: links（对位 getLinks/LinkDetector/OpenLinkAction 命令面）")
{
    TestEditor t("see https://example.com now\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestLinkProvider provider;
    editor::linkProviderRegistry().registerProvider(&provider);

    // getLinks：provider 收集。
    editor::LinksList list;
    editor::OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->content();
    CHECK(editor::getLinks(target, list));
    CHECK((list.links.size()) == (1));

    // LinkDetector.getLinkOccurrence 命中 URL 区间内位置。
    editor::LinkDetector detector(editor);
    editor::Link link;
    CHECK(detector.getLinkOccurrence(1, 5, link)); // URL 起始列附近

    editor::linkProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2: linkedEditing（对位 updateRanges/syncRanges/cancel 命令面）")
{
    TestEditor t("abc\ndef\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestLinkedEditingProvider provider;
    editor::linkedEditingRangeProviderRegistry().registerProvider(&provider);

    // 贡献注册（linkedEditing.ts :568）。
    editor::LinkedEditingContribution *controller = editor::LinkedEditingContribution::get(editor);
    REQUIRE(controller != nullptr);

    // updateRanges 命中两区间。
    CHECK(controller->updateRanges(true));
    CHECK((controller->rangesAsBytePositions().size()) == (2));
    CHECK(controller->onTypeRenameInputVisible());

    // syncRanges：打字模拟（reference 区间文本改写）→ 其余区间回填（"abc" → "xyz"）。
    editor->send(SCI_BEGINUNDOACTION);
    editor->send(SCI_SETTARGETRANGE, 0, 3);
    editor->send(SCI_REPLACETARGET, 3, reinterpret_cast<sptr_t>("xyz"));
    editor->send(SCI_ENDUNDOACTION);
    controller->syncRanges();
    const QByteArray text = editor->content();
    CHECK(text.contains("xyz"));
    CHECK_FALSE(text.contains("abc"));

    // cancelLinkedEditingInput（基准 :411 EditorCommand）。
    runCommand(QStringLiteral("cancelLinkedEditingInput"));
    CHECK_FALSE(controller->onTypeRenameInputVisible());

    editor::linkedEditingRangeProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2: rename（对位 RenameController run/accept + editor.action.rename）")
{
    TestEditor t("foo\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestRenameProvider provider;
    editor::renameProviderRegistry().registerProvider(&provider);

    // 贡献注册（rename.ts :415）。
    editor::RenameController *controller = editor::RenameController::get(editor);
    REQUIRE(controller != nullptr);

    // run → prepareRename 命中进入改名态。
    CHECK(controller->run());
    CHECK(controller->isRenaming());
    CHECK((controller->prepareRange().startColumn) == (1));

    // accept → edits 应用。
    CHECK(controller->accept(QStringLiteral("bar")));
    CHECK_EQ(editor->content().toStdString(), "bar\n");
    CHECK_FALSE(controller->isRenaming());

    // editor.action.rename action 注册（rename.ts :416）。
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.rename")) != nullptr);
    CHECK(runCommand(QStringLiteral("_executePrepareRename")).toBool());

    editor::renameProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2: parameterHints（对位 trigger/prev/next/close + _executeSignatureHelpProvider）")
{
    TestEditor t("foo(1)\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestSignatureHelpProvider provider;
    editor::signatureHelpProviderRegistry().registerProvider(&provider);

    // 贡献注册（parameterHints.ts :143）。
    editor::ParameterHintsController *controller = editor::ParameterHintsController::get(editor);
    REQUIRE(controller != nullptr);

    // triggerParameterHints action（'editor.action.triggerParameterHints'）。
    CHECK(runCommand(QStringLiteral("editor.action.triggerParameterHints")).toBool());
    CHECK(controller->model().hasHints());
    CHECK((controller->model().hints().signatures.size()) == (1));

    // prev/next（载体差异 3：多签名游标；单签名 wrap 不变）。
    CHECK(controller->next());
    CHECK((controller->model().hints().activeSignature) == (0));

    // closeParameterHints。
    runCommand(QStringLiteral("closeParameterHints"));
    CHECK_FALSE(controller->model().hasHints());

    // _executeSignatureHelpProvider（provideSignatureHelp.ts :66）。
    const QVariant result = runCommand(QStringLiteral("_executeSignatureHelpProvider"));
    CHECK((result.toInt()) == (1));

    editor::signatureHelpProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2: quickAccess（对位 gotoLine parsePosition + gotoSymbol '@' + commands '>'）")
{
    TestEditor t("l1\nl2\nl3\nl4\nl5\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // 基准 provider 的 activeTextEditorControl / 0 基偏移记忆由工作台子类给出；
    // 测试侧给出同形子类，只为驱动基类的解析面。
    class TestGotoLineProvider final : public editor::AbstractGotoLineQuickAccessProvider
    {
    public:
        explicit TestGotoLineProvider(editor::ICodeEditor *target) : m_target(target) {}

        QString prefix() const override { return QStringLiteral(":"); }
        QString placeholder() const override { return QStringLiteral("Go to line"); }

    protected:
        editor::ICodeEditor *activeTextEditorControl() const override { return m_target; }
        std::unique_ptr<::nextpilot::plotscope::base::IDisposable>
        onDidActiveTextEditorControlChange(std::function<void()>) override
        {
            return ::nextpilot::plotscope::base::toDisposable([]() {});
        }
        bool useZeroBasedOffset() const override { return m_zeroBased; }
        void setUseZeroBasedOffset(bool value) override { m_zeroBased = value; }

    private:
        editor::ICodeEditor *m_target;
        bool m_zeroBased = false;
    };

    class TestGotoSymbolProvider final : public editor::AbstractGotoSymbolQuickAccessProvider
    {
    public:
        explicit TestGotoSymbolProvider(editor::ICodeEditor *target) : m_target(target) {}

        QString prefix() const override { return QStringLiteral("@"); }
        QString placeholder() const override { return QStringLiteral("Go to symbol"); }

        QList<editor::IGotoSymbolQuickPickItem> symbolsFor(editor::ICodeEditor *target, const QString &query) const
        {
            return provideSymbols(target, query);
        }

    protected:
        editor::ICodeEditor *activeTextEditorControl() const override { return m_target; }
        std::unique_ptr<::nextpilot::plotscope::base::IDisposable>
        onDidActiveTextEditorControlChange(std::function<void()>) override
        {
            return ::nextpilot::plotscope::base::toDisposable([]() {});
        }

    private:
        editor::ICodeEditor *m_target;
    };

    class TestCommandsProvider final : public editor::AbstractEditorCommandsQuickAccessProvider
    {
    public:
        explicit TestCommandsProvider(editor::ICodeEditor *target) : m_target(target) {}

        QString prefix() const override { return QStringLiteral(">"); }
        QString placeholder() const override { return QStringLiteral("Go to command"); }

    protected:
        editor::ICodeEditor *activeTextEditorControl() const override { return m_target; }
        std::unique_ptr<::nextpilot::plotscope::base::IDisposable>
        onDidActiveTextEditorControlChange(std::function<void()>) override
        {
            return ::nextpilot::plotscope::base::toDisposable([]() {});
        }

    private:
        editor::ICodeEditor *m_target;
    };

    // gotoLine：行号解析（gotoLineQuickAccess.ts parsePosition）。
    TestGotoLineProvider gotoLine(editor);
    auto parsed = gotoLine.parsePosition(editor, QStringLiteral("3"));
    CHECK((parsed.lineNumber) == (3));
    parsed = gotoLine.parsePosition(editor, QStringLiteral("3:2"));
    CHECK((parsed.column) == (2));
    // ':offset' 偏移模式（1 基 → 0 基换算）。
    parsed = gotoLine.parsePosition(editor, QStringLiteral(":1"));
    CHECK(parsed.inOffsetMode);
    CHECK((parsed.lineNumber) == (1));
    // 无效输入 → 提示语。
    parsed = gotoLine.parsePosition(editor, QStringLiteral(":"));
    CHECK(parsed.lineNumber == 0);
    CHECK_FALSE(parsed.label.isEmpty());

    // gotoSymbol：'@' 前缀符号查询（无 provider → 空表）。
    TestGotoSymbolProvider gotoSymbol(editor);
    CHECK(gotoSymbol.symbolsFor(editor, QStringLiteral("@")).isEmpty());

    // commands：'>' 编辑器动作全量。
    TestCommandsProvider commands(editor);
    const auto items = commands.getEditorCommands(QStringLiteral(""));
    CHECK(items.size() > 10);
    CHECK_FALSE(commands.getEditorCommands(QStringLiteral("Rename Symbol")).isEmpty());
}

TEST_CASE("editor e1-c2: gotoSymbol（对位 referencesModel + goToCommands 注册面 + _execute*Provider）")
{
    TestEditor t("useSym\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestDefinitionProvider defProvider;
    TestReferenceProvider refProvider;
    editor::definitionProviderRegistry().registerProvider(&defProvider);
    editor::referenceProviderRegistry().registerProvider(&refProvider);

    // ReferencesModel：排序分组 + 平铺（referencesModel.ts :80-110）。
    editor::LocationLink a;
    a.uri = QStringLiteral("test://b");
    a.range = {3, 1, 3, 5};
    editor::LocationLink b;
    b.uri = QStringLiteral("test://a");
    b.range = {2, 1, 2, 5};
    editor::ReferencesModel model({b, a});
    CHECK((model.groups().size()) == (2)); // 按 uri 排序分组
    CHECK_EQ(model.groups().first().uri.toStdString(), "test://a");

    // nearestReference。
    editor::OneReference nearest;
    CHECK(model.nearestReference(QStringLiteral("test://a"), 2, 3, nearest));
    CHECK((nearest.range.startLineNumber) == (2));

    // 15 动作 + 2 symbolNavigation 命令注册面。
    for (const char *id :
         {"editor.action.revealDefinition", "editor.action.revealDefinitionAside", "editor.action.peekDefinition",
          "editor.action.revealDeclaration", "editor.action.peekDeclaration", "editor.action.goToTypeDefinition",
          "editor.action.peekTypeDefinition", "editor.action.goToImplementation", "editor.action.peekImplementation",
          "editor.action.goToReferences", "editor.action.referenceSearch.trigger"})
    {
        CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QLatin1String(id)) != nullptr);
    }
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.gotoNextSymbolFromResult")) !=
          nullptr);

    // _execute*Provider 十命令（goToSymbol.ts :101-160 registerModelAndPositionCommand
    // 面）：返回 _sortedAndDeduped 的 Location 数组形状（{uri, range{...}}）。
    const QVariant defLinks = runCommand(QStringLiteral("_executeDefinitionProvider"));
    CHECK(defLinks.canConvert<QVariantList>());
    CHECK((defLinks.toList().size()) == (1));
    if (!defLinks.toList().isEmpty())
    {
        const QVariantMap loc = defLinks.toList().first().toMap();
        CHECK(loc.contains(QStringLiteral("uri")));
        CHECK(loc.value(QStringLiteral("range")).toMap().contains(QStringLiteral("startLineNumber")));
    }
    CHECK((runCommand(QStringLiteral("_executeReferenceProvider")).toList().size()) == (3));
    // _executeDeclarationProvider（:121-124，API 面在 goToSymbol.h 已承载）。
    CHECK((runCommand(QStringLiteral("_executeDeclarationProvider")).toList().size()) == (0)); // 无 provider 注册

    // CommandsRegistry 别名面（:310/:339/:372/:859 四条 alias，转发目标动作执行）。
    runCommand(QStringLiteral("editor.action.goToDeclaration"), QVariantMap());
    runCommand(QStringLiteral("editor.action.openDeclarationToTheSide"), QVariantMap());
    runCommand(QStringLiteral("editor.action.previewDeclaration"), QVariantMap());
    runCommand(QStringLiteral("editor.action.showReferences"), QVariantMap());

    // editor.action.findReferences（:834-855）：args {uri, position} 契约驱动
    // → ReferencesModel('References') → toggleWidget。
    QVariantMap frArgs;
    frArgs.insert(QStringLiteral("uri"), editor->modelUri());
    QVariantMap frPos;
    frPos.insert(QStringLiteral("lineNumber"), 1);
    frPos.insert(QStringLiteral("column"), 4);
    frArgs.insert(QStringLiteral("position"), frPos);
    runCommand(QStringLiteral("editor.action.findReferences"), frArgs);
    editor::ReferencesController *frRefs = editor::ReferencesController::get(editor);
    REQUIRE(frRefs != nullptr);
    CHECK(frRefs->isWidgetOpen());

    // goToDefinition reveal（goto 分支 → 首目标 reveal）。
    runCommand(QStringLiteral("editor.action.revealDefinition"));

    editor::definitionProviderRegistry().unregisterProvider(&defProvider);
    editor::referenceProviderRegistry().unregisterProvider(&refProvider);
}

TEST_CASE("editor e1-c2: codeAction（对位 getCodeActions/filtersAction/quickFix 命令族）")
{
    TestEditor t("code\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestCodeActionProvider provider;
    editor::codeActionProviderRegistry().registerProvider(&provider);

    // getCodeActions 全量收集（codeAction.ts :100）：source 类动作须显式请求
    //（types.ts:58 mayIncludeActionsOfKind 语义）。
    editor::CodeActionFilter allFilter;
    allFilter.includeSourceActions = true;
    const editor::CodeActionSet all = editor::getCodeActions(editor, editor::core::IRange{1, 1, 1, 5},
                                                             editor::CodeActionTriggerType::Invoke, allFilter);
    CHECK((all.validActions.size()) == (3));

    // include 过滤（refactor）。
    editor::CodeActionFilter refactorFilter;
    refactorFilter.include = editor::HierarchicalKind(QStringLiteral("refactor"));
    const editor::CodeActionSet refactors = editor::getCodeActions(
        editor, editor::core::IRange{1, 1, 1, 5}, editor::CodeActionTriggerType::Invoke, refactorFilter);
    CHECK((refactors.validActions.size()) == (1));

    // 7 命令注册面（codeActionCommands.ts :460-540）。
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.quickFix")) != nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.refactor")) != nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.sourceAction")) != nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.organizeImports")) !=
          nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.fixAll")) != nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.autoFix")) != nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.codeAction")) != nullptr);

    // quickFix（filter=undefined → 3 条，IfSingle 不自动应用，呈现面 gap——载体空承载）。
    runCommand(QStringLiteral("editor.action.quickFix"));
    CHECK_FALSE(editor->content().contains("// fixed"));
    // editor.action.codeAction（args {kind:'quickfix'}）→ 恰一条 → IfSingle 应用。
    QVariantMap codeActionArgs;
    codeActionArgs.insert(QStringLiteral("kind"), QStringLiteral("quickfix"));
    runCommand(QStringLiteral("editor.action.codeAction"), codeActionArgs);
    CHECK(editor->content().contains("// fixed"));

    editor::codeActionProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2: hover（对位 contentHoverComputer + 13 动作注册面）")
{
    TestEditor t("sym\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestHoverProvider provider;
    editor::hoverProviderRegistry().registerProvider(&provider);

    // 贡献注册（hoverContribution.ts :22）。
    editor::ContentHoverController *controller = editor::ContentHoverController::get(editor);
    REQUIRE(controller != nullptr);

    // showContentHover：计算命中 + 记账。
    editor::core::IRange range{1, 1, 1, 4};
    CHECK(controller->showContentHover(range));
    CHECK(controller->isHoverVisible());
    CHECK((controller->lastResult().contents.size()) == (1));

    // 冗长度游标（increase/decrease）。
    CHECK(controller->increaseVerbosity());
    CHECK((controller->verbosityLevel()) == (1));
    CHECK(controller->decreaseVerbosity());

    // 13 动作注册面（hoverContribution.ts :24-36）。
    for (const char *id :
         {editor::hoverActionIds::SHOW_OR_FOCUS_HOVER_ACTION_ID,
          editor::hoverActionIds::SHOW_DEFINITION_PREVIEW_HOVER_ACTION_ID, editor::hoverActionIds::HIDE_HOVER_ACTION_ID,
          editor::hoverActionIds::SCROLL_UP_HOVER_ACTION_ID, editor::hoverActionIds::SCROLL_DOWN_HOVER_ACTION_ID,
          editor::hoverActionIds::SCROLL_LEFT_HOVER_ACTION_ID, editor::hoverActionIds::SCROLL_RIGHT_HOVER_ACTION_ID,
          editor::hoverActionIds::PAGE_UP_HOVER_ACTION_ID, editor::hoverActionIds::PAGE_DOWN_HOVER_ACTION_ID,
          editor::hoverActionIds::GO_TO_TOP_HOVER_ACTION_ID, editor::hoverActionIds::GO_TO_BOTTOM_HOVER_ACTION_ID,
          editor::hoverActionIds::INCREASE_HOVER_VERBOSITY_ACTION_ID,
          editor::hoverActionIds::DECREASE_HOVER_VERBOSITY_ACTION_ID})
    {
        CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QLatin1String(id)) != nullptr);
    }

    // hide。
    runCommand(QLatin1String(editor::hoverActionIds::HIDE_HOVER_ACTION_ID));
    CHECK_FALSE(controller->isHoverVisible());

    editor::hoverProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2: suggest（对位 provideSuggestionItems/completionModel/命令族）")
{
    TestEditor t("fo\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestCompletionProvider provider;
    editor::completionItemProviderRegistry().registerProvider(&provider);

    // provideSuggestionItems（suggest.ts :210）。
    editor::CompletionItemModel items;
    editor::CompletionOptions options;
    CHECK(editor::provideSuggestionItems(editor, 1, 1, options, items));
    CHECK((items.items.size()) == (3));

    // completionModel：前缀过滤（"fo" 命中 foo/foobar，"bar" 为 snippet 仍留）+
    // 排序（snippetSortOrder::Bottom → snippet 殿后）。
    editor::CompletionModel model;
    model.set(items.items, QStringLiteral("fo"), editor::SnippetSortOrder::Bottom);
    // 前缀 "fo" 命中 foo/foobar（"bar" 不匹配前缀且子序列无 'f' → 过滤，对位基准
    // completionModel.ts :100-130 word 前缀面）。
    CHECK((model.filteredCount()) == (2));
    const editor::CompletionItem &last = model.items().last();
    CHECK(last.kind == editor::CompletionItemKind::Variable);

    // 贡献 + 命令注册面（suggestController.ts :835/:842-1030）。
    editor::SuggestController *controller = editor::SuggestController::get(editor);
    REQUIRE(controller != nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("editor.action.triggerSuggest")) !=
          nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("acceptSelectedSuggestion")) != nullptr);
    CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QStringLiteral("selectNextSuggestion")) != nullptr);

    // triggerSuggest → 3 项 → selectFirst → accept 插入（正文变 "foobar\n"）。
    CHECK(controller->triggerSuggest(false));
    CHECK(controller->model().isSuggestWidgetVisible());
    controller->selectLastSuggestion();
    CHECK(controller->acceptSelectedSuggestion());
    CHECK_FALSE(controller->model().isSuggestWidgetVisible());
    CHECK(editor->content().contains("bar"));

    editor::completionItemProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2: 贡献注册表完整性（对位 codeEditorContributions 装配面）")
{
    const auto contributions = editor::EditorExtensionsRegistry::getEditorContributions();
    QStringList ids;
    for (const auto &c : contributions)
        ids << c.id;
    for (const char *expected :
         {"editor.linkDetector", "editor.contrib.linkedEditing", "editor.contrib.renameController",
          "editor.controller.parameterHints", "editor.contrib.referencesController",
          "editor.contrib.contentHoverController", "editor.contrib.suggestController"})
    {
        CHECK(ids.contains(QLatin1String(expected)));
    }
}

// ==================== 增量回归 ====================

#include "editor/contrib/suggest/browser/suggestMemory.h"
#include "editor/contrib/suggest/browser/wordDistance.h"
#include "editor/contrib/suggest/browser/suggestOvertypingCapturer.h"
#include "editor/contrib/suggest/browser/suggestInlineCompletions.h"
#include "editor/contrib/gotoSymbol/browser/link/clickLinkGesture.h"
#include "editor/contrib/gotoSymbol/browser/link/goToDefinitionAtPosition.h"
#include "editor/contrib/hover/browser/contentHoverWidget.h"
#include "editor/contrib/codeAction/browser/lightBulbWidget.h"
#include "editor/contrib/format/browser/format.h"

TEST_CASE("editor e1-c2 gaps: suggestMemory（对位 NoMemory/LRUMemory/PrefixMemory/Service）")
{
    editor::core::Position pos{1, 4};
    editor::CompletionItem a, b;
    a.label = QStringLiteral("foo");
    a.kind = editor::CompletionItemKind::Function;
    a.insertText = QStringLiteral("foo");
    b.label = QStringLiteral("bar");
    b.kind = editor::CompletionItemKind::Variable;
    b.insertText = QStringLiteral("bar");

    // LRUMemory：memorize → select 命中 recency。
    editor::LRUMemory lru;
    lru.memorize(QStringLiteral("cpp"), pos, a);
    QList<editor::CompletionItem> items{a, b};
    CHECK(lru.select(QStringLiteral("cpp"), pos, QString(), items) == 0);
    lru.memorize(QStringLiteral("cpp"), pos, b);
    CHECK(lru.select(QStringLiteral("cpp"), pos, QString(), items) == 1);

    // 行尾空白 → 回退默认 select（LRUMemory :87-89 面）。
    CHECK(lru.select(QStringLiteral("cpp"), pos, QStringLiteral(" "), items) == 0);

    // PrefixMemory：前缀键命中 + 子前缀回退。
    editor::PrefixMemory prefix;
    prefix.memorize(QStringLiteral("cpp"), pos, b);
    CHECK(prefix.select(QStringLiteral("cpp"), pos, QStringLiteral("bar"), items) == 1);

    // SuggestMemoryService：默认 'first' 策略（无配置注入）。
    editor::SuggestMemoryService service;
    CHECK(service.select(QStringLiteral("cpp"), pos, QString(), items) == 0);
}

TEST_CASE("editor e1-c2 gaps: wordDistance/overtypingCapturer（对位同构承载）")
{
    TestEditor t("{\nint foo;\nint bar = foo;\n}\n");

    // localityBonus 关 → None（恒 0）。
    auto none = editor::createWordDistance(&t.editor, editor::core::Position{3, 13}, false);
    editor::CompletionItem item;
    item.label = QStringLiteral("foo");
    CHECK(none->distance(editor::core::Position{3, 13}, item) == 0);

    // 开 → 括号域命中：Keyword 恒远（2<<20），普通词按块距返回。
    editor::CompletionItem kw;
    kw.kind = editor::CompletionItemKind::Keyword;
    kw.label = QStringLiteral("int");
    auto local = editor::createWordDistance(&t.editor, editor::core::Position{3, 13}, true);
    CHECK(local->distance(editor::core::Position{3, 13}, kw) == (2 << 20));

    // overtypingCapturer：捕获 → take 回放 → 锁定保持旧账 → 空选区清账。
    editor::OvertypingCapturer capturer;
    capturer.capture(QStringLiteral("old"), false, false);
    CHECK(capturer.take(0) == QStringLiteral("old"));
    capturer.lock();
    capturer.capture(QStringLiteral("x"), false, false); // 锁定不捕获（旧账保持）
    CHECK(capturer.take(0) == QStringLiteral("old"));
    capturer.unlock();
    capturer.capture(QString(), false, true); // 空选区清账
    CHECK(capturer.take(0).isEmpty());
}

TEST_CASE("editor e1-c2 gaps: suggestInlineCompletions（对位 provideInlineCompletions）")
{
    TestEditor t("fo\n");
    TestCompletionProvider provider;
    editor::completionItemProviderRegistry().registerProvider(&provider);

    editor::SuggestInlineCompletions inlineCompletions;
    inlineCompletions.registerSelf();

    editor::OutlineTarget target;
    target.uri = t.editor.modelUri();
    target.languageId = t.editor.languageId();
    target.source = t.editor.content();

    editor::InlineCompletionContext ctx;
    ctx.triggerKind = editor::InlineCompletionTriggerKind::Automatic;
    const editor::InlineCompletions out = inlineCompletions.provideInlineCompletions(target, 1, 3, ctx);
    // 词尾 "fo" → 前缀收集命中（供 inline 呈现的 items 面）。
    CHECK(out.items.size() >= 1);

    // selectedSuggestionInfo → 早退。
    ctx.hasSelectedSuggestionInfo = true;
    CHECK(inlineCompletions.provideInlineCompletions(target, 1, 3, ctx).items.isEmpty());
    editor::completionItemProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2 gaps: suggestModel.onDidType（触发字符挂点）")
{
    TestEditor t("");
    class TriggerCharProvider final : public editor::CompletionItemProvider
    {
    public:
        QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
        QStringList triggerCharacters() const override { return {QStringLiteral(".")}; }
        editor::CompletionList provideCompletionItems(const editor::OutlineTarget &, int, int,
                                                      const editor::CompletionContext &) override
        {
            editor::CompletionItem item;
            item.label = QStringLiteral("member");
            editor::CompletionList list;
            list.suggestions.append(item);
            return list;
        }
    };
    TriggerCharProvider provider;
    editor::completionItemProviderRegistry().registerProvider(&provider);

    editor::SuggestModel model(&t.editor);
    CHECK_FALSE(model.onDidType(QStringLiteral("x"))); // 非触发字符
    CHECK(model.onDidType(QStringLiteral(".")));       // 触发字符 → auto 触发
    CHECK(model.isSuggestWidgetVisible());
    model.cancel();
    editor::completionItemProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2 gaps: clickLinkGesture/goToDefinitionAtPosition（挂点面）")
{
    TestEditor t("int foo;\nint bar = foo;\n");

    // goToDefinitionAtPosition 贡献：注册面 + 光标装饰路径。
    auto *contribution = editor::GotoDefinitionAtPositionEditorContribution::get(&t.editor);
    CHECK(contribution != nullptr);
    TestDefinitionProvider definitionProvider;
    editor::definitionProviderRegistry().registerProvider(&definitionProvider);
    contribution->startFindDefinitionFromCursor(1, 6);
    QApplication::processEvents();
    editor::definitionProviderRegistry().unregisterProvider(&definitionProvider);
    contribution->dispose();

    // ClickLinkGesture：非触发修饰键的 mouse move → 无装饰事件断言（信号面存在性）。
    editor::ClickLinkGesture gesture(&t.editor);
    bool executed = false;
    QObject::connect(&gesture, &editor::ClickLinkGesture::onExecute, [&executed]() { executed = true; });
    QMouseEvent release(QEvent::MouseButtonRelease, QPointF(10, 10), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&t.editor, &release);
    CHECK_FALSE(executed); // 无 Ctrl → 不执行
}

TEST_CASE("editor e1-c2 gaps: triggerOnTypeFormatting/autoIndent（'\\n' 缩进继承）")
{
    TestEditor t("    int a;\n");

    // 换行 autoIndent：光标移至第 2 行行首 → 缩进继承上一行。
    const int pos = static_cast<int>(t.editor.positionFromLineColumn(1, 0));
    t.editor.send(SCI_SETCURRENTPOS, pos);
    CHECK(editor::triggerOnTypeFormatting(&t.editor, QLatin1Char('\n')));
    const QString line2 = QString::fromUtf8(reinterpret_cast<const char *>(
        t.editor.send(SCI_GETRANGEPOINTER, pos, static_cast<int>(t.editor.send(SCI_LINELENGTH, 1)))));
    CHECK(line2.startsWith(QStringLiteral("    ")));

    // provider 路径：OnTypeFormatting provider 注册后按 provider 编辑应用。
    class OnTypeProvider final : public editor::OnTypeFormattingEditProvider
    {
    public:
        QStringList languageIds() const override { return {QStringLiteral("cpp")}; }
        QList<editor::TextEdit> provideOnTypeFormattingEdits(const editor::OutlineTarget &, int line1, int column1,
                                                             QChar ch) override
        {
            Q_UNUSED(line1);
            Q_UNUSED(column1);
            Q_UNUSED(ch);
            editor::TextEdit edit;
            edit.range = editor::core::IRange{1, 1, 1, 1};
            edit.newText = QStringLiteral("// typed");
            return {edit};
        }
    };
    OnTypeProvider provider;
    editor::OnTypeFormattingEditProviderRegistry::instance().registerProvider(&provider);
    CHECK(editor::triggerOnTypeFormatting(&t.editor, QLatin1Char(';')));
    CHECK(t.editor.content().startsWith("// typed"));
    editor::OnTypeFormattingEditProviderRegistry::instance().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2 gaps: lightBulb/hover widgets（呈现面存在性）")
{
    TestEditor t("int a;\n");
    editor::LightBulbWidget bulb(&t.editor);
    bulb.updateAtLine(1, true);
    CHECK(bulb.isVisible());
    bulb.updateAtLine(1, false);
    CHECK_FALSE(bulb.isVisible());

    editor::ContentHoverWidget hover(&t.editor);
    hover.showAt({QStringLiteral("hover text")}, 1, 1);
    CHECK(hover.isVisible());
    hover.hide();
    CHECK_FALSE(hover.isVisible());

    // FormatOnType 贡献注册面。
    const auto contributions = editor::EditorExtensionsRegistry::getEditorContributions();
    QStringList ids;
    for (const auto &c : contributions)
        ids << c.id;
    CHECK(ids.contains(QStringLiteral("editor.contrib.autoFormat")));
    CHECK(ids.contains(QStringLiteral("editor.contrib.quickFixEditor")));
    CHECK(ids.contains(QStringLiteral("editor.contrib.gotodefinitionatposition")));
}

// ==================== E1-C 收口（suggest 备选/tab completions + goToLocations） ====================

TEST_CASE(
    "editor e1-c2 收口: suggest 备选保留 + toggle 记账（对位 suggestAlternatives.ts + suggestController.ts :478-1115）")
{
    TestEditor t("fo\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestCompletionProvider provider;
    editor::completionItemProviderRegistry().registerProvider(&provider);

    editor::SuggestController *controller = editor::SuggestController::get(editor);
    REQUIRE(controller != nullptr);

    // 17 命令注册面（:842-1115：新增 toggleExplainMode/toggleSuggestionFocus/
    // insertBestCompletion/insertNextSuggestion/insertPrevSuggestion）。
    for (const char *id : {"toggleExplainMode", "toggleSuggestionFocus", "insertBestCompletion", "insertNextSuggestion",
                           "insertPrevSuggestion"})
    {
        CHECK(editor::EditorExtensionsRegistry::getEditorCommand(QLatin1String(id)) != nullptr);
    }

    // toggle 记账面（toggleDetails/toggleDetailsFocus/toggleExplainMode 呈现面 gap →
    // 记账翻转，头注载体差异 5 先例扩展）。
    CHECK_FALSE(controller->explainModeVisible());
    runCommand(QStringLiteral("toggleExplainMode"));
    CHECK(controller->explainModeVisible());
    runCommand(QStringLiteral("toggleExplainMode"));
    CHECK_FALSE(controller->explainModeVisible());
    runCommand(QStringLiteral("toggleSuggestionFocus"));
    CHECK(controller->detailsFocusVisible());

    // KeepAlternativeSuggestions（:478-493）：accept 后备选集记账 → insertNext/
    // insertPrev 循环插入（undo-then-insert 同构，载体差异 7）。光标置于词尾
    // （word 区间面 → accept 替换 word 而非单点插入）。备选记账面 = 'hasOtherSuggestions'
    // context key（对位 suggestAlternatives.ts :14 OtherSuggestions RawContextKey）。
    editor->send(SCI_SETSEL, 2, 2);
    CHECK(controller->triggerSuggest(false));
    controller->selectLastSuggestion();            // index 2 = "bar"（snippet 殿后，Bottom 排序）
    CHECK(controller->acceptSelectedSuggestion()); // 插入 bar + 备选保留
    CHECK(controller->alternatives().hasOtherSuggestions());
    // 备选循环在 CompletionModel.items()（过滤+排序面）上：filtered = [foo, foobar]
    // （snippet "bar" 被 word 前缀过滤）——末项回环 move 2→1 = foobar（对位 :64-75
    // _moveIndex 在 CompletionModel 上移位 + 末项回环仍算有备选，基准 :69-81）。
    runCommand(QStringLiteral("insertNextSuggestion")); // undo(bar) + 插入 foobar（move 2→1）
    CHECK_MESSAGE(std::string(editor->content().toHex().constData()) == "666f6f6261720a",
                  editor->content().toHex().constData()); // "foobar\n"
    runCommand(QStringLiteral("insertPrevSuggestion"));   // undo(foobar) + 插入 foo（move 1→0）
    CHECK_MESSAGE(std::string(editor->content().toHex().constData()) == "666f6f0a",
                  editor->content().toHex().constData()); // "foo\n"

    // 光标移动复位监听（对位 suggestAlternatives.ts :21/:61 onDidChangeCursorPosition
    // → reset）：光标一动备选集清账（事件源 statusChanged → 走 revealPosition 面）。
    editor->revealPosition(1, 1);
    CHECK_FALSE(controller->alternatives().hasOtherSuggestions());

    // hideSuggestWidget → :313 alternatives.reset（cancelSuggestWidget 复位挂点）。
    editor->send(SCI_SETSEL, 2, 2);
    CHECK(controller->triggerSuggest(false));
    controller->selectLastSuggestion();
    CHECK(controller->acceptSelectedSuggestion());
    CHECK(controller->alternatives().hasOtherSuggestions());
    runCommand(QStringLiteral("hideSuggestWidget"));
    CHECK_FALSE(controller->alternatives().hasOtherSuggestions());

    editor::completionItemProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2 收口: insertBestCompletion（对位 triggerSuggestAndAcceptBest :609-668）")
{
    TestEditor t("fo bar\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    TestCompletionProvider provider;
    editor::completionItemProviderRegistry().registerProvider(&provider);

    // fallback 'tab' 探针（对位 :614-619 executeCommand(arg.fallback)，缺省 'tab'）。
    static int s_tabProbeCalls = 0;
    s_tabProbeCalls = 0;
    nextpilot::plotscope::commands::commandsRegistry().registerCommand(QStringLiteral("tab"),
                                                                       [](const QVariantMap &) -> QVariant {
                                                                           ++s_tabProbeCalls;
                                                                           return QVariant();
                                                                       });

    // 光标词尾（对位 WordContextKey.AtEnd 前置——前置 key 装配未实现，命令面直发）。
    editor->send(SCI_SETSEL, 2, 2);
    CHECK(runCommand(QStringLiteral("insertBestCompletion")).toBool());
    CHECK_MESSAGE(std::string(editor->content().toHex().constData()) == "666f6f206261720a",
                  editor->content().toHex().constData()); // "foo bar\n"（memory 未注入 → topScore 首项）
    CHECK(s_tabProbeCalls == 0);                          // 产生编辑 → 不走 fallback。

    // 复跑：光标置于 "foo" 词尾（word 区间 (1,1)-(1,4)，textNow "foo" == insertText
    // "foo"）→ makesTextEdit=false → 执行 fallback 'tab'（对位 :655-657），文档不变。
    editor->send(SCI_SETSEL, 3, 3);
    runCommand(QStringLiteral("insertBestCompletion"));
    CHECK(s_tabProbeCalls == 1); // fallback 已执行（对位 :618 executeCommand('tab')）。
    CHECK_MESSAGE(std::string(editor->content().toHex().constData()) == "666f6f206261720a",
                  editor->content().toHex().constData()); // "foo bar\n" 不变。

    editor::completionItemProviderRegistry().unregisterProvider(&provider);
}

TEST_CASE("editor e1-c2 收口: editor.action.goToLocations（对位 :770-806 + GenericGoToLocationAction :735）")
{
    TestEditor t("line1\nline2\n");
    scintillaeditor::ScintillaEditorWidget *editor = &t.editor;

    // args 按基准形状：resource uri + position{lineNumber,column} + locations
    // （Location[] = {uri, range{startLineNumber,startColumn,endLineNumber,endColumn}}）。
    const QString uri = editor->modelUri();
    QVariantMap pos;
    pos.insert(QStringLiteral("lineNumber"), 1);
    pos.insert(QStringLiteral("column"), 1);

    const auto makeLoc = [&uri](int ln, int cl) {
        QVariantMap range;
        range.insert(QStringLiteral("startLineNumber"), ln);
        range.insert(QStringLiteral("startColumn"), cl);
        range.insert(QStringLiteral("endLineNumber"), ln);
        range.insert(QStringLiteral("endColumn"), cl);
        QVariantMap loc;
        loc.insert(QStringLiteral("uri"), uri);
        loc.insert(QStringLiteral("range"), range);
        return loc;
    };

    QVariantMap args;
    args.insert(QStringLiteral("uri"), uri);
    args.insert(QStringLiteral("position"), pos);
    args.insert(QStringLiteral("locations"), QVariantList{makeLoc(2, 5)});

    // 单目标 + 不传 multiple：gotoLocation 缺省回落 'peek'（载体差异 4：配置键未实现，
    // editorOptions.ts:2252 默认值）且 count==1 → goto 分支首目标跳转（:209-215）。
    runCommand(QStringLiteral("editor.action.goToLocations"), args);
    CHECK((editor->currentLine()) == (2));
    CHECK((editor->currentColumn()) == (5));

    // 多目标 + 不传 multiple：默认 'peek' 且 count>1 → peek 分支（:176-179）。
    args.insert(QStringLiteral("locations"), QVariantList{makeLoc(2, 5), makeLoc(2, 1)});
    runCommand(QStringLiteral("editor.action.goToLocations"), args);
    editor::ReferencesController *refs = editor::ReferencesController::get(editor);
    REQUIRE(refs != nullptr);
    CHECK(refs->isWidgetOpen());
    refs->closeWidget();

    // 多目标 multiple='goto'：跳首目标，不开 peek（:209-215 + :229-233 put 记账面）。
    args.insert(QStringLiteral("multiple"), QStringLiteral("goto"));
    runCommand(QStringLiteral("editor.action.goToLocations"), args);
    CHECK((editor->currentLine()) == (2));
    CHECK((editor->currentColumn()) == (5));
    CHECK_FALSE(refs->isWidgetOpen());

    // 多目标 multiple='gotoAndPeek'：跳首目标后再开 peek（:216-220）。
    args.insert(QStringLiteral("multiple"), QStringLiteral("gotoAndPeek"));
    runCommand(QStringLiteral("editor.action.goToLocations"), args);
    CHECK((editor->currentLine()) == (2));
    CHECK((editor->currentColumn()) == (5));
    CHECK(refs->isWidgetOpen());
    refs->closeWidget();

    // peek 分支：openInPeek → ReferencesController.toggleWidget（:230 peek 分支）。
    args.insert(QStringLiteral("multiple"), QStringLiteral("goto"));
    args.insert(QStringLiteral("openInPeek"), true);
    runCommand(QStringLiteral("editor.action.goToLocations"), args);
    CHECK(refs->isWidgetOpen());
    refs->closeWidget();

    // 空 locations → 无结果面（:141-146 MessageController 呈现面未实现 → 空分支早退）。
    args.insert(QStringLiteral("locations"), QVariantList{});
    runCommand(QStringLiteral("editor.action.goToLocations"), args);
    CHECK_FALSE(refs->isWidgetOpen());

    // peekLocations（:808-830）：goToLocations 的 openInPeek=true 薄封装（转发）。
    QVariantMap peekArgs;
    peekArgs.insert(QStringLiteral("uri"), uri);
    peekArgs.insert(QStringLiteral("position"), pos);
    peekArgs.insert(QStringLiteral("locations"), QVariantList{makeLoc(2, 5)});
    runCommand(QStringLiteral("editor.action.peekLocations"), peekArgs);
    refs = editor::ReferencesController::get(editor);
    REQUIRE(refs != nullptr);
    CHECK(refs->isWidgetOpen());

    // showReferences（:859 registerCommandAlias → peekLocations）：别名面直达转发。
    QVariantMap aliasArgs;
    aliasArgs.insert(QStringLiteral("uri"), uri);
    aliasArgs.insert(QStringLiteral("position"), pos);
    aliasArgs.insert(QStringLiteral("locations"), QVariantList{makeLoc(2, 1)});
    runCommand(QStringLiteral("editor.action.showReferences"), aliasArgs);
    CHECK(refs->isWidgetOpen());
}
