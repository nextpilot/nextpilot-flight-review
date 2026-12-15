#include "ScintillaEditorContribution.h"

#include "ScintillaEditorProvider.h"
#include "ScintillaEditorWidget.h"
#include "platform/actions/common/actions.h" // MenuId::editorContext
#include "platform/commands/common/commands.h"
#include "platform/contextkey/browser/contextKeyService.h"
#include "platform/contextview/browser/contextView.h" // IContextMenuMenuDelegate / Extensions::ContextMenuService
#include "platform/configuration/common/configurationService.h"
#include "platform/files/common/files.h"
#include "platform/files/common/fileService.h"
#include "platform/quickinput/common/quickInput.h" // 面包屑 useQuickPick → quickAccess
#include "editor/common/services/languageService.h"
#include "platform/theme/common/themeService.h"
#include "workbench/common/contributions.h"
#include "workbench/common/editor.h" // DEFAULT_EDITOR_ASSOCIATION（对位基准 workbench/common/editor.ts:39）
#include "workbench/contrib/debug/common/debugModel.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "workbench/services/statusbar/browser/statusbar.h"

#include <QApplication>
#include <QDebug>
#include <QWidget>

#include <memory>

namespace nextpilot::plotscope::scintillaeditor {

namespace {
constexpr const char *kOwner = "core.scintillaEditor";
// 默认编辑器归位：viewType 即 DEFAULT_EDITOR_ASSOCIATION.id（"default"），旧的
// "editor.scintilla" viewType 不再存在（issue §③.1）。对位基准 test.ts:1563 的
// registerEditor('*', { id: 'default', ... }) 注册范式。
constexpr const char *kViewType = workbench::DEFAULT_EDITOR_ASSOCIATION.id;
} // namespace

ScintillaEditorContribution::ScintillaEditorContribution(
    const nextpilot::plotscope::instantiation::ServicesAccessor &accessor)
{
    using namespace nextpilot::plotscope;
    m_registry = accessor.get(workbench::Extensions::EditorResolverService);
    auto *theme = accessor.get(workbench::Extensions::ThemeService);
    // 只取 statusbar 公开接口（对位 VSCode IStatusbarService），不碰外壳实现类型 StatusbarService，
    // 遵守 src/contrib/AGENTS.md:24「contrib 只链 ps_minimal 公开面、不链外壳实现」。
    // 接口读回面已在 Workbench::startup 早期（Starting contribution 之前）就位。
    m_statusbar = accessor.get(workbench::Extensions::StatusbarService);
    if (!m_registry)
        return;

    // 语言声明（对位 VSCode contributes.languages）：Scintilla 是本产品语言集的 lexer
    // 提供者，语言声明随它走。后缀→languageId 的唯一事实源是 ILanguageService，
    // lexer 工厂只按 languageId 造 lexer（Scintilla 不自持后缀表）。
    // 语言 id / 后缀对位 VSCode 1.148.0 内置语言（c/cpp/json/yaml/markdown/shellscript/...）。
    m_languages = accessor.get(workbench::Extensions::LanguageService);
    if (m_languages)
    {
        // icon 形参 = 对位 VSCode contributes.languages[].icon 的 seti 基础图标 id，
        // 供文件图标 languageIds 兜底层（WorkbenchThemeService::fileIconIdFor）在
        // 文件名/扩展名未命中时经 ILanguageService 取用。
        const auto reg = [this](const QString &id, const QStringList &extensions, const QString &alias,
                                const QString &mime, const QString &setiIcon, const QStringList &filenames = {}) {
            workbench::ILanguageContribution lang;
            lang.id = id;
            lang.extensions = extensions;
            lang.filenames = filenames;
            lang.aliases = {alias};
            lang.mimetypes = {mime};
            lang.iconLight = setiIcon;
            lang.iconDark = setiIcon; // Seti 图标自带 light/dark SVG，同名 id 由资源层选主题
            m_languages->registerLanguage(lang);
        };
        reg(QStringLiteral("python"), {QStringLiteral(".py"), QStringLiteral(".pyw")}, QStringLiteral("Python"),
            QStringLiteral("text/x-python"), QStringLiteral("python"));
        reg(QStringLiteral("lua"), {QStringLiteral(".lua")}, QStringLiteral("Lua"), QStringLiteral("text/x-lua"),
            QStringLiteral("lua"));
        reg(QStringLiteral("cpp"),
            {QStringLiteral(".c"), QStringLiteral(".h"), QStringLiteral(".cc"), QStringLiteral(".cpp"),
             QStringLiteral(".cxx"), QStringLiteral(".hpp"), QStringLiteral(".hh"), QStringLiteral(".hxx")},
            QStringLiteral("C/C++"), QStringLiteral("text/x-c++src"), QStringLiteral("cpp"));
        reg(QStringLiteral("json"), {QStringLiteral(".json")}, QStringLiteral("JSON"),
            QStringLiteral("application/json"), QStringLiteral("json"));
        reg(QStringLiteral("yaml"), {QStringLiteral(".yaml"), QStringLiteral(".yml")}, QStringLiteral("YAML"),
            QStringLiteral("text/x-yaml"), QStringLiteral("yml"));
        reg(QStringLiteral("markdown"), {QStringLiteral(".md"), QStringLiteral(".markdown")},
            QStringLiteral("Markdown"), QStringLiteral("text/x-markdown"), QStringLiteral("markdown"));
        reg(QStringLiteral("shellscript"), {QStringLiteral(".sh"), QStringLiteral(".bash"), QStringLiteral(".zsh")},
            QStringLiteral("Shell Script"), QStringLiteral("text/x-shellscript"), QStringLiteral("shell"));
        // CMakeLists.txt 是精确文件名（无标准后缀），与 .cmake 后缀合并为一次声明。
        reg(QStringLiteral("cmake"), {QStringLiteral(".cmake")}, QStringLiteral("CMake"),
            QStringLiteral("text/x-cmake"), QStringLiteral("default"), {QStringLiteral("CMakeLists.txt")});
        reg(QStringLiteral("css"), {QStringLiteral(".css")}, QStringLiteral("CSS"), QStringLiteral("text/css"),
            QStringLiteral("css"));
        reg(QStringLiteral("html"), {QStringLiteral(".html"), QStringLiteral(".htm")}, QStringLiteral("HTML"),
            QStringLiteral("text/html"), QStringLiteral("html"));
        // 对位 VSCode 1.148.0 内置语言：xml 有独立 languageId（不并入 html）。
        // lexer 工厂与配色表对 "xml"（lmHTML / SCE_H_*）与 "html" 是两个分支，
        // languageId 必须区分，否则 createLexer("xml")/styleTableFor("xml") 不可达。
        reg(QStringLiteral("xml"), {QStringLiteral(".xml"), QStringLiteral(".xsl")}, QStringLiteral("XML"),
            QStringLiteral("text/xml"), QStringLiteral("xml"));
        reg(QStringLiteral("sql"), {QStringLiteral(".sql")}, QStringLiteral("SQL"), QStringLiteral("text/x-sql"),
            QStringLiteral("db"));
        reg(QStringLiteral("ini"), {QStringLiteral(".ini"), QStringLiteral(".conf"), QStringLiteral(".properties")},
            QStringLiteral("INI"), QStringLiteral("text/x-ini"), QStringLiteral("config"));
        // Makefile / GNUmakefile 是精确文件名，与 .mk 后缀合并为一次声明。
        reg(QStringLiteral("makefile"), {QStringLiteral(".mk")}, QStringLiteral("Makefile"),
            QStringLiteral("text/x-makefile"), QStringLiteral("makefile"),
            {QStringLiteral("Makefile"), QStringLiteral("GNUmakefile")});
        reg(QStringLiteral("diff"), {QStringLiteral(".diff"), QStringLiteral(".patch")}, QStringLiteral("Diff"),
            QStringLiteral("text/x-diff"), QStringLiteral("default"));
        reg(QStringLiteral("bat"), {QStringLiteral(".bat"), QStringLiteral(".cmd")}, QStringLiteral("Batch"),
            QStringLiteral("text/x-bat"), QStringLiteral("windows"));
        // F12：常用语言补齐（对位 VSCode 1.148.0 内置语言 id / 后缀 / Seti 图标 id）。
        // C-like 语言由 lmCPP + keyword 表着色；Rust/Ruby 由各自独立 lexer 着色。
        reg(QStringLiteral("javascript"),
            {QStringLiteral(".js"), QStringLiteral(".jsx"), QStringLiteral(".mjs"), QStringLiteral(".cjs")},
            QStringLiteral("JavaScript"), QStringLiteral("text/javascript"), QStringLiteral("js"));
        reg(QStringLiteral("typescript"), {QStringLiteral(".ts"), QStringLiteral(".tsx")}, QStringLiteral("TypeScript"),
            QStringLiteral("text/x-typescript"), QStringLiteral("typescript"));
        reg(QStringLiteral("java"), {QStringLiteral(".java")}, QStringLiteral("Java"), QStringLiteral("text/x-java"),
            QStringLiteral("java"));
        reg(QStringLiteral("go"), {QStringLiteral(".go")}, QStringLiteral("Go"), QStringLiteral("text/x-go"),
            QStringLiteral("go"));
        reg(QStringLiteral("swift"), {QStringLiteral(".swift")}, QStringLiteral("Swift"),
            QStringLiteral("text/x-swift"), QStringLiteral("swift"));
        reg(QStringLiteral("rust"), {QStringLiteral(".rs")}, QStringLiteral("Rust"), QStringLiteral("text/x-rust"),
            QStringLiteral("rust"));
        reg(QStringLiteral("ruby"), {QStringLiteral(".rb"), QStringLiteral(".rake"), QStringLiteral(".gemspec")},
            QStringLiteral("Ruby"), QStringLiteral("text/x-ruby"), QStringLiteral("ruby"),
            {QStringLiteral("Rakefile"), QStringLiteral("Gemfile")});
    }

    const workbench::IWebviewEditor editor = editorDeclaration();

    // 光标位置项由 EditorStatusContribution 的 status.editor.selection 单一承载（对位基准
    // editorStatus.ts:517）；scintilla contrib 不再注册第二套 editor.scintilla.cursor，
    // widget 侧经 IStatusbarService::updateEntry("status.editor.selection", ...) 推真实行列。

    // 对位 VSCode BreakpointEditorContribution 注入 IDebugService（contrib 只依赖 ps_minimal 公开面接口）。
    auto *debug = accessor.get(workbench::Extensions::DebugService);
    // 对位 VSCode TextFileWorkingCopy：文本读盘经 platform IFileService 注入。
    // ConfigSpecs（workbench IConfigurationService）供 widget 读 editor.minimap.*（对位 VSCode
    // IEditorMinimapOptions）；bare 测试构造可为空，widget 回退默认值。
    auto *configuration = accessor.get(workbench::Extensions::ConfigSpecs);

    // 编辑区右键（对位 VSCode editor.onContextMenu → MenuId.EditorContext）：组合根注入
    // IContextMenuService，handler 在右键时置 editorWritable 键并按 EditorContext 弹菜单，
    // 与旧 textEditorFallbackContribution 的注入同构。bare 测试构造无此服务时 handler 为空，
    // widget 回退 Scintilla 原生右键（不崩）。
    auto *ctxMenuSvc = accessor.get(workbench::Extensions::ContextMenuService);
    std::function<void(const QPoint &)> contextMenuHandler;
    if (ctxMenuSvc)
    {
        contextMenuHandler = [ctxMenuSvc](const QPoint &screenPos) {
            commands::contextKeyService().set(commands::ContextKeyScope::View, QStringLiteral("editorWritable"), true);
            struct EditorDelegate final : workbench::IContextMenuMenuDelegate
            {
                QPoint screenPos;
                QRect getAnchor() const override { return QRect(screenPos, QSize(1, 1)); }
                QString menuId() const override { return workbench::MenuId::editorContext(); }
            } delegate;
            delegate.screenPos = screenPos;
            ctxMenuSvc->showContextMenu(delegate);
        };
    }
    // 对位 VSCode breadcrumbs.useQuickPick=true：quickAccess 服务注入 provider，后者下发各视图。
    auto *quickInput = accessor.get(quickinput::Extensions::QuickInputService);
    m_provider = std::make_unique<ScintillaEditorProvider>(theme, m_statusbar, debug, accessor.get(files::kFileService),
                                                           m_languages, configuration, std::move(contextMenuHandler),
                                                           quickInput);
    m_registration = m_registry->registerEditor(editor, m_provider.get());

    // 对位 VSCode `editor.action.toggleWordWrap`（workbench/contrib/codeEditor/browser/toggleWordWrap.ts:55）：
    // 作用于当前聚焦的 Scintilla 编辑器；handler 现取焦点，不捕获构造期对象。
    m_wordWrapCommand = nextpilot::plotscope::commands::commandsRegistry().registerCommand(
        QStringLiteral("editor.action.toggleWordWrap"),
        [](const nextpilot::plotscope::instantiation::ServicesAccessor &, const QVariantMap &) {
            ScintillaEditorWidget *editor = ScintillaEditorWidget::fromFocus(QApplication::focusWidget());
            return QVariant(editor ? editor->toggleWordWrap() : false);
        });

    // 对位 VSCode `actions.find`（findController.ts:61 / Ctrl+F）：显示查找浮层。
    m_findCommand = nextpilot::plotscope::commands::commandsRegistry().registerCommand(
        QStringLiteral("actions.find"),
        [](const nextpilot::plotscope::instantiation::ServicesAccessor &, const QVariantMap &args) {
            ScintillaEditorWidget *editor = ScintillaEditorWidget::fromFocus(QApplication::focusWidget());
            // 对位基准 findController.ts:573/1022 的 `!editor.hasModel()` 早退：
            // 无模型（空编辑器）不显示查找浮层。基准的 readOnly 早退无 C++ 对位
            // （ScintillaEditorWidget 无 readOnly 选项，属 C++/Qt 差异豁免）。
            if (!editor || !editor->hasModel())
                return QVariant(false);
            editor->revealFind(args.value(QStringLiteral("replace")).toBool());
            return QVariant(true);
        });

    // 对位 VSCode `editor.action.startFindReplaceAction`（findController.ts:1004 / Ctrl+H）：
    // 独立命令（基准 FIND_IDS.StartFindReplaceAction），显示带替换行的查找浮层。
    // 键位在 workbench 默认表声明；这里只注册命令 handler，与 Ctrl+F 的两条命令并列。
    m_findReplaceCommand = nextpilot::plotscope::commands::commandsRegistry().registerCommand(
        QStringLiteral("editor.action.startFindReplaceAction"),
        [](const nextpilot::plotscope::instantiation::ServicesAccessor &, const QVariantMap &) {
            ScintillaEditorWidget *editor = ScintillaEditorWidget::fromFocus(QApplication::focusWidget());
            // 对位基准 findController.ts:1022 的 `!editor.hasModel()` 早退（readOnly 无 C++ 对位）。
            if (!editor || !editor->hasModel())
                return QVariant(false);
            editor->revealFind(true);
            return QVariant(true);
        });
}

workbench::IWebviewEditor ScintillaEditorContribution::editorDeclaration()
{
    workbench::IWebviewEditor editor;
    editor.viewType = QString::fromLatin1(kViewType);
    editor.displayName = QString::fromLatin1(workbench::DEFAULT_EDITOR_ASSOCIATION.displayName);
    editor.owner = QString::fromLatin1(kOwner);
    // 对位基准 test.ts:1563：默认编辑器以 glob '*' 注册（id='default', priority=default）。
    // '*' 覆盖所有资源；settings/extension/webviewPanel/workspaceTrust 四类 scheme 由
    // resolver 的 globMatchesResource 排除（对位基准 :484-489），不会抢设置页等宿主编辑器。
    workbench::ContributedEditorSelector universalSelector;
    universalSelector.filenamePattern = QStringLiteral("*");
    editor.selector.append(universalSelector);
    // default：命中 selector 即默认接管；语言未注册时按纯文本显示（不装 lexer）。
    editor.priority = workbench::EditorPriority::Default;
    return editor;
}

void ScintillaEditorContribution::dispose()
{
    // IDisposable 析构不自动触发撤销 lambda（对位 VSCode dispose 契约）：
    // 必须显式 dispose() 再 reset()，否则命令/编辑器声明会残留在全局注册表。
    if (m_findReplaceCommand)
        m_findReplaceCommand->dispose();
    m_findReplaceCommand.reset();
    if (m_findCommand)
        m_findCommand->dispose();
    m_findCommand.reset();
    if (m_wordWrapCommand)
        m_wordWrapCommand->dispose();
    m_wordWrapCommand.reset();
    if (m_registration)
        m_registration->dispose();
    m_registration.reset();
    m_provider.reset();
    // 撤销本贡献声明的语言（对位基准 registerLanguage 返回的 IDisposable）。
    if (m_languages)
    {
        for (const char *id : {"python", "lua", "cpp", "json", "yaml", "markdown", "shellscript", "cmake", "css",
                               "html", "xml", "sql", "ini", "makefile", "diff", "bat"})
            m_languages->unregisterLanguage(QString::fromLatin1(id));
        m_languages = nullptr;
    }
}

} // namespace nextpilot::plotscope::scintillaeditor

namespace {

// 自注册 TU：静态对象在加载期把本贡献注册进 workbench（对位 VSCode 的模块副作用导入）。
// 构造函数标 noexcept —— registerWorkbenchContribution2 只是往 registry 塞 descriptor，
// 不抛异常；同时满足 clang-tidy 23 的 bugprone-throwing-static-initialization（静态初
// 始化不可抛），避免在升级后的 CI 上报 finding。对位 PlotEditorContribution.cpp 的同款修法。
struct ScintillaEditorContributionRegistrar
{
    ScintillaEditorContributionRegistrar() noexcept
    {
        using namespace nextpilot::plotscope;
        workbench::registerWorkbenchContribution2(
            QStringLiteral("core.scintillaEditor"),
            [](const instantiation::ServicesAccessor &a) {
                // make_unique 内的 new 由 std 管理异常语义，
                // 避免 clang-tidy 23 的 unhandled-exception-at-new；
                // release 后裸指针交回 descriptor factory，语义不变。
                return std::make_unique<scintillaeditor::ScintillaEditorContribution>(a).release();
            },
            workbench::WorkbenchPhase::BlockStartup);
    }
};
[[maybe_unused]] const ScintillaEditorContributionRegistrar g_scintillaEditorContributionRegistered;

} // namespace
