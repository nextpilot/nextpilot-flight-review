#include "Workbench.h"
// 工作台在装配期构造 ViewsService/EditorService：accessor 取 ViewRegistry 需要完整类型。
#include "workbench/common/views/ViewRegistry.h"

#include <cstdio>

#include "EditorService.h"
#include "StatusbarService.h"
#include "ViewsService.h"
#include "CommandPalette.h"
#include "QuickAccessProvider.h"
#include "workbench/contrib/files/browser/AbstractTextEditor.h"
#include "workbench/contrib/files/browser/TextEditorProvider.h"
#include "workbench/contrib/files/browser/FileExplorerContribution.h"
#include "workbench/common/editor/ResourceRef.h"
#include "platform/commands/common/CommandsRegistry.h"
#include "KeybindingDialog.h"
#include "keybinding/KeybindingsRegistry.h"
#include "contextkey/RawContextKey.h"
#include "ActionBar.h"

#include "ActivityBar.h"

#include <DockManager.h>
#include "SARibbonBar.h"
#include "parts/activitybar/ActivitybarPart.h"
#include "parts/editor/EditorPart.h"
#include "parts/Layout.h"
#include "parts/panel/PanelPart.h"
#include "parts/titlebar/TitlebarPart.h"
#include "parts/sidebar/SidebarPart.h"
#include "parts/views/ViewPane.h"

#include "PanelReferenceValidator.h"

#include <QHBoxLayout>
#include "platform/actions/common/MenuId.h"
#include "platform/actions/common/MenuRegistry.h"
#include "IconRegistry.h" // 缩略图绘制器归业务 contributions，工作台只查 base 的 IconRegistry
#include "WorkbenchThemeService.h"

#include "platform/commands/common/CommandService.h"
#include "IExtensionService.h"
#include "InstantiationService.h"
#include "workbench/common/contributions/IWorkbenchContributionsRegistry.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workbench/services/extensions/browser/ExtensionService.h"
#include "platform/theme/common/IThemeService.h"
#include "IThemeTokensService.h"
#include "WorkbenchActions.h"
#include "BuiltinExtensions.h"
#include "parts/views/WorkbenchViewContributions.h"
#include "workbench/workbench.common.main.h"
#include "platform/instantiation/common/extensions.h"
#include "base/common/Result.h"
#include "workbench/common/contributions/Contribution.h"
#include "platform/environment/include/environment/EnvironmentService.h"
#include "platform/workspace/include/workspace/WorkspaceService.h"
#include "platform/storage/include/storage/StorageService.h"
#include "platform/notification/include/notification/NotificationService.h"
#include "platform/dialogs/include/dialogs/DialogService.h"
#include "platform/telemetry/include/telemetry/NullTelemetryService.h"
#include "workbench/contrib/settings/browser/ConfigurationService.h"

#include "SARibbonMainWindow.h"

#include <QApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <QTextBlock>
#include <QAction>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <algorithm>

#include <QCloseEvent>
#include <QJsonArray>
#include <QSet>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QMenu>
#include <QMessageBox>
#include <QStyle>
#include <QResource>
#include <QSaveFile>
#include <QShowEvent>
#include <QTimer>
#include <QStatusBar>

using namespace nextpilot::plotscope::foundation;
using namespace nextpilot::plotscope::workbench;
using nextpilot::plotscope::commands::CommandMetadata;
using namespace nextpilot::plotscope::product;
using nextpilot::plotscope::configuration::ConfigurationScope;
using nextpilot::plotscope::storage::StorageScope;

// SARibbon 是**静态库**：它的 qrc 资源（主题配色 JSON、图标等）不会随
// 链接自动初始化——静态库的目标文件若未被引用，链接器会直接丢弃，
// 于是主题加载失败并退回内置 QSS（表现为启动时一条警告 + 观感降级）。
//
// Q_INIT_RESOURCE 展开成 `extern int qInitResources_xxx();`，
// 声明会带上当前命名空间——所以要在**全局作用域**的函数里调用它。
// 具名全局函数：Q_INIT_RESOURCE 展开的 extern 声明会带上所在命名空间，
// 放在匿名 namespace 里仍会变成 ns::qInitResources_xxx() 而链接不上。
// 放在**全局作用域**才与资源文件里生成的符号一致。
static void initSaribbonResources() { Q_INIT_RESOURCE(SARibbonResource); }

namespace nextpilot::plotscope::workbench {

namespace {

// 工作台写进上下文键服务的键（VSCode 形状：由 owner 就地声明 RawContextKey，
// 不再有全局"契约键唯一表"）。键名沿点号命名空间，供 when 表达式引用。
const commands::RawContextKey<QString> kActivityActive(QStringLiteral("activity.active"), QString());
const commands::RawContextKey<QString> kEditorActive(QStringLiteral("editor.active"), QString());
const commands::RawContextKey<bool> kEditorMultiTab(QStringLiteral("editor.multiTab"), false);
const commands::RawContextKey<bool> kEditorClosable(QStringLiteral("editor.closable"), false);

// 工作台自用的服务标识：类型化 accessor 取用，不再走字符串 locator。
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::workbench::IThemeTokensService>
    kThemeTokensId{"theme.tokens.readback"};
constexpr nextpilot::plotscope::instantiation::ServiceIdentifier<nextpilot::plotscope::workbench::ViewRegistry>
    kViewRegistryId{"views.registry"};

} // namespace

Workbench::Workbench(const product::ProductConfiguration &spec, const QString &settingsPath,
                     const QString &extensionsDir, QWidget *parent)
    : SARibbonMainWindow(parent,
                         // UseRibbonFrame    = 无边框（framelesshelper 接管拖拽/缩放/贴边，
                         //                     并由 SARibbon 自绘窗口按钮）
                         // UseRibbonMenuBar = 用 ribbon 条取代系统菜单栏
                         SARibbonMainWindowStyleFlag::UseRibbonFrame | SARibbonMainWindowStyleFlag::UseRibbonMenuBar),
      m_spec(spec), m_settingsPath(settingsPath), m_extensionsDir(extensionsDir)
{
    initSaribbonResources();

    // 窗口标题来自产品 spec；工作台内不写死任何产品名（契约 §19/§20）。
    setWindowTitle(m_spec.displayName);
    resize(1280, 800);

    // 菜单栏说明：SARibbonMainWindow 已经把 **ribbon 条**装进了 QMainWindow 的
    // 菜单槽（menuWidget）。QMainWindow 的 menuBar 与 menuWidget 是**同一个槽位**
    // —— 调 setMenuBar(nullptr) 会把 ribbon 一起清掉，所以这里不再另建 QMenuBar；
    // 真正的动作由模块/工具箱声明到 ribbon 分组里。

    // 容器与壳服务在 startup() 建立（对位 `Workbench.startup()` → `initServices()`），
    // 构造期只存产品身份与路径。贡献注册表是模块级单例，不在这里建。
}

Workbench::~Workbench()
{
    // 关窗时保存窗口状态：几何 + ADS 布局 + ribbon 页签。
    // 声明式快照，重启后可恢复；数据/扩展缺失时安全降级。
    saveState();
    // 撤掉命令接缝：注入的 lambda 捕获 this 与 m_commands（都是窗口的成员）。
    setCommandHooks(nullptr, nullptr);
    // 4/4：扩展/贡献的 dispose 可能访问 Workbench 服务，必须在宿主成员析构前完成。
    // 成员析构顺序与声明相反（platform 服务最后析构），这里显式先收扩展与贡献。
    workbenchContributionsRegistry().disposeAll();
}

nextpilot::plotscope::workbench::ExtensionService *Workbench::extensionImpl() const
{
    return dynamic_cast<nextpilot::plotscope::workbench::ExtensionService *>(m_extensionService);
}

void Workbench::startup()
{
    if (m_started)
        return;
    m_started = true;

    // 0) 对位基准 startup() → initServices()：服务由全局 descriptor 表登记，
    //    容器按 descriptor 建实例并负责 dispose（`new InstantiationService(serviceCollection, true)`）。
    registerWorkbenchServices();

    m_serviceCollection = std::make_shared<instantiation::ServiceCollection>();
    instantiation::ServiceCollection &collection = *m_serviceCollection;
    for (const auto &d : instantiation::getSingletonServiceDescriptors())
        d.insert(collection);

    // 入口级覆盖：环境/工作区带产品与路径参数（基准由 desktop 侧 set 进 collection）。
    const QString settingsDir = m_settingsPath.isEmpty() ? QString() : QFileInfo(m_settingsPath).absolutePath();
    std::shared_ptr<const instantiation::IDescriptor> environmentDescriptor =
        std::make_shared<instantiation::SyncDescriptor<environment::IEnvironmentService>>(
            [this, settingsDir](const instantiation::ServicesAccessor &) {
                return new environment::EnvironmentService(environment::EnvironmentService::Options{
                    QCoreApplication::applicationDirPath(), settingsDir,
                    m_extensionsDir.isEmpty() ? qEnvironmentVariable("PS_EXTENSIONS_DIR") : m_extensionsDir, false});
            });
    collection.set(kEnvironmentServiceId, environmentDescriptor);
    std::shared_ptr<const instantiation::IDescriptor> workspaceDescriptor =
        std::make_shared<instantiation::SyncDescriptor<workspace::IWorkspaceContextService>>(
            [this](const instantiation::ServicesAccessor &) {
                return new workspace::WorkspaceService(
                    m_spec.workspaceFolder.isEmpty() ? QStringList{} : QStringList{m_spec.workspaceFolder});
            });
    collection.set(kWorkspaceServiceId, workspaceDescriptor);
    // 现成实例在集合上 set（对位基准 `workbench.ts` 的 `serviceCollection.set(...)`）：
    // 进程级单例（Registry.as / INSTANCE）只借指针，容器不拥有。
    collection.set(kWorkbenchContributionsRegistryId,
                   static_cast<IWorkbenchContributionsRegistry *>(&workbenchContributionsRegistry()));

    m_rootServices = std::make_unique<instantiation::InstantiationService>(m_serviceCollection);

    // 取用指针：实例归容器，Workbench 只借。
    const auto accessor = m_rootServices->accessor();
    m_services = m_rootServices.get();
    m_configuration = accessor.get(kConfigurationServiceId);
    m_statusbar = accessor.get(kStatusbarSpecServiceId);
    m_log = accessor.get(kLogServiceId);
    m_theme = accessor.get(kThemeManagerServiceId);
    // 接口读回面（VSCode `vscode.theme`）：同一实例再登记一份，容器不拥有、不析构。
    m_serviceCollection->set(kThemeServiceId, static_cast<IThemeService *>(m_theme));
    m_environmentService = accessor.get(kEnvironmentServiceId);
    m_storageService = accessor.get(kStorageServiceId);
    m_workspaceService = accessor.get(kWorkspaceServiceId);
    m_notificationService = accessor.get(kNotificationServiceId);
    m_dialogService = accessor.get(kDialogServiceId);
    m_telemetryService = accessor.get(kTelemetryServiceId);
    // 命令服务先取：容器按创建逆序 dispose，扩展析构会反注册自己的命令
    // （HelloExtension::dispose -> unregisterCommand），必须早于命令服务销毁。
    m_commandService = dynamic_cast<commands::CommandService *>(accessor.get(kCommandServiceId));
    m_extensionService = accessor.get(kExtensionServiceId);
    m_menuRegistry = accessor.get(kMenuRegistryServiceId);
    m_viewRegistry = accessor.get(kViewRegistryServiceId);
    m_contributionRegistry = accessor.get(kWorkbenchContributionsRegistryId);
    m_configurationSpecs = accessor.get(kConfigSpecServiceId);

    // 1) 标准内置清单（shell/builtinViews/Settings/files）+ 骨架视图声明。
    //    内置入口直接登记，声明 core.* owner 占位。
    registerStandardBuiltinExtensions(*this);
    if (!registerWorkbenchViews(m_rootServices.get()))
        qWarning() << "[Workbench] 工作台内置视图注册失败";

    // 2) 贡献阶段顺序：core 的 Starting contribution 先 declare 占位（防抢注）。
    m_contributionRegistry->instantiate(*m_rootServices, LifecyclePhase::Starting);
    // 3) core 占位完成后，才把 startup 前缓冲的外部扩展登记进表（防抢注关键）。
    for (const PendingExtension &pending : m_pendingExtensions)
        if (!extensionImpl()->registerExtension(pending.description, pending.factory))
            qWarning() << "[Workbench] 扩展登记失败:" << pending.description.identifier;
    m_pendingExtensions.clear();
    // 4) 启动扩展服务：扫描/登记归 ExtensionService（对位它的 initialize）。
    m_extensionService->initialize();
    registerWorkbenchActions(*m_menuRegistry, commands::commandsRegistry());

    // 5) build（renderWorkbench）：骨架 + 部件 + 命令层。
    build(m_rootServices.get(), *m_commandService, m_extensionService, *m_menuRegistry);

    // 6) 其余生命周期阶段。
    m_contributionRegistry->instantiate(*m_rootServices, LifecyclePhase::Ready);
    m_contributionRegistry->instantiate(*m_rootServices, LifecyclePhase::Restored);
    m_contributionRegistry->instantiate(*m_rootServices, LifecyclePhase::Eventually);
}

bool Workbench::registerExtension(const ExtensionDescription &description,
                                  std::function<IWorkbenchContribution *()> factory)
{
    ExtensionDescription external = description;
    external.isBuiltin = false;
    return queueOrRegister(std::move(external), std::move(factory), false);
}

bool Workbench::registerBuiltinExtension(const ExtensionDescription &description,
                                         std::function<IWorkbenchContribution *()> factory)
{
    ExtensionDescription builtin = description;
    builtin.isBuiltin = true;
    return queueOrRegister(std::move(builtin), std::move(factory), true);
}

bool Workbench::queueOrRegister(ExtensionDescription description, std::function<IWorkbenchContribution *()> factory,
                                bool builtin)
{
    // 外部扩展的命名空间边界：core/app 是工作台内置保留区，外部借用会抢 view/owner/命令。
    if (!builtin && (description.identifier.startsWith(QStringLiteral("core.")) ||
                     description.identifier.startsWith(QStringLiteral("app."))))
    {
        qWarning() << "[Workbench] reserved extension id rejected:" << description.identifier;
        return false;
    }
    if (description.identifier.isEmpty())
    {
        qWarning() << "[Workbench] invalid extension registration:" << description.identifier;
        return false;
    }

    // 内置清单在 startup 内、容器服务已齐，直接入表；外部扩展在 startup 前缓冲，
    // 待 core Starting 占位完成后由 startup 统一登记（防抢注）。
    if (builtin || m_started)
        return extensionImpl()->registerExtension(description, std::move(factory));

    for (const PendingExtension &pending : m_pendingExtensions)
        if (pending.description.identifier == description.identifier)
        {
            qWarning() << "[Workbench] duplicate extension id:" << description.identifier;
            return false;
        }

    PendingExtension pending;
    pending.description = std::move(description);
    pending.factory = std::move(factory);
    m_pendingExtensions.push_back(std::move(pending));
    return true;
}

// 视图页开关动作：按 IViewsService 的声明动态注册，工作台内不出现任何业务 viewId 字面量。
// 动作 id = "view.toggleDock." + viewId；标签/图标取声明（名称空则回退 viewId）。
// 调用时机：扩展激活（IExtensionService::activateByEvent）之后、rebuildRibbon() 之前——声明此时才齐。
void Workbench::declareViewToggleCommands()
{
    if (!m_viewsService || !m_menuRegistry || !m_extensionService)
        return; // 构建前/未装配：无视图声明可枚举，保持空

    // 组 → 页映射取自扩展 contributes 的页/组声明；只给 MenuRegistry 定 MenuId。
    QHash<QString, QString> groupPage;
    const auto extensions = m_extensionService->getExtensions();
    for (const auto &page : nextpilot::plotscope::workbench::ribbonPagesOf(extensions))
        for (const auto &group : nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, page.id))
            groupPage.insert(group.id, page.id);

    int order = 0;
    for (const QString &area : {QStringLiteral("sidebar"), QStringLiteral("auxiliaryBar"), QStringLiteral("panel")})
    {
        for (const auto &container : m_viewsService->containersIn(area))
        {
            for (const auto &view : m_viewsService->viewsInContainer(container.id))
            {
                nextpilot::plotscope::workbench::UiAction a;
                a.id = QStringLiteral("view.toggleDock.") + view.id;
                a.label = view.name.isEmpty() ? view.id : view.name;
                a.slotId = QStringLiteral("ribbon.group.view.panels");
                a.icon = view.icon;
                a.order = order++;
                // 命令面：id 是工作台自己的命名空间，handler 归工作台（runShellAction）。
                // 此处早于 buildCommandLayer，直接借 CommandService 的注册表，避免元数据丢失。
                if (!m_commandService)
                    continue;
                auto &commandRegistry = m_commandService->registry();
                CommandMetadata toggle;
                toggle.id = a.id;
                toggle.title = a.label;
                toggle.category = QStringLiteral("视图");
                toggle.icon = a.icon;
                toggle.provider = QStringLiteral("app.shell");
                (void)commandRegistry.addCommandMetadata(toggle);
                const QString toggleId = a.id;
                commandRegistry.registerCommand(toggleId, [this, toggleId](const QVariantMap &) {
                    using nextpilot::plotscope::foundation::Result;
                    QString error;
                    if (runShellAction(toggleId, &error))
                        return Result<QVariant>(QVariant(true));
                    return Result<QVariant>(
                        nextpilot::plotscope::foundation::fail(QStringLiteral("E_COMMAND_FAILED"), error));
                });

                // 元数据就位后再挂菜单项，避免 menuChanged 触发的首次 rebuild 读到无元数据项。
                const QString pageId = groupPage.value(a.slotId);
                if (!pageId.isEmpty())
                    m_menuRegistry->appendMenuItem(
                        nextpilot::plotscope::workbench::MenuId::menubar(pageId),
                        nextpilot::plotscope::workbench::IMenuItem{a.id, a.slotId, QString(), QVariant(), a.order,
                                                                   QStringLiteral("core.workbench")});
            }
        }
    }
}

void Workbench::build(nextpilot::plotscope::instantiation::InstantiationService *services,
                      nextpilot::plotscope::commands::CommandService &commands,
                      nextpilot::plotscope::workbench::IExtensionService *extensions,
                      nextpilot::plotscope::workbench::MenuRegistry &menus)
{
    m_services = services;
    m_commandService = &commands;
    m_extensionService = extensions;
    m_menuRegistry = &menus;

    // 工作台读回服务（裁定 52441633 §三 + 52442006 Step 4）：格式提示/扩展主题 token/
    // Ribbon 页组/视图声明都经 workbench 接口；实现由装配层注册进服务容器。
    // 尚未装配（build 前/冒烟极简装配）时保持 nullptr，各读回点退化为空。
    using namespace nextpilot::plotscope::instantiation;
    using namespace nextpilot::plotscope::workbench;
    if (services)
    {
        m_themeTokensService = services->accessor().get(kThemeTokensId);
    }

    // 工作台部件：VSCode Workbench 结构——Layout 持 ADS，各 Part 持自己区域的状态。
    m_layout = std::make_unique<Layout>();
    m_parts.ribbon = std::make_unique<TitlebarPart>();
    m_parts.activitybar = std::make_unique<ActivitybarPart>();
    m_parts.sidebar = std::make_unique<SidebarPart>();
    m_parts.panel = std::make_unique<PanelPart>();
    m_parts.editor = std::make_unique<EditorPart>();
    m_parts.statusbar = std::make_unique<StatusbarPart>();
    m_parts.viewPane = std::make_unique<ViewPane>();

    // 读回服务由用它的 Part 借用持有：Activity 声明归 ActivitybarPart，Ribbon 页归 TitlebarPart。
    m_parts.ribbon->setMenuRegistry(m_menuRegistry);
    m_parts.ribbon->setCommandsRegistry(&m_commandService->registry());
    m_parts.viewPane->setMenuRegistry(m_menuRegistry);
    // 部件间协作：Activity 需要停靠表（Layout）、左栏成员表（SidebarPart）与页签（TitlebarPart）。
    m_parts.activitybar->attachWorkbench(m_layout.get(), m_parts.sidebar.get(), m_parts.ribbon.get());
    // Part 只借用工作台内的 dock 登记表与归属查询，不复制状态；登记进 Layout 后
    // 整体尺寸变化由 Layout 统一分发给各 Part。
    m_parts.sidebar->attach(
        m_layout.get(), [this](const QString &key) { return m_layout->pageDock(key); },
        [this](const QString &key) { return m_parts.activitybar->activityForPanel(key); });
    m_parts.panel->attach(
        [this](nextpilot::plotscope::workbench::ViewContainerLocation location) {
            return m_layout->panels().value(location, nullptr);
        },
        [this](nextpilot::plotscope::workbench::ViewContainerLocation location) {
            return m_layout->docksByArea().value(location);
        });
    m_parts.panel->setPanelCount([this]() { return int(m_layout->panels().size()); });
    // 状态栏由 QMainWindow 懒建；读数与写入面归 StatusbarPart。
    m_parts.statusbar->attach(statusBar());
    for (Part *part : {static_cast<Part *>(m_parts.ribbon.get()), static_cast<Part *>(m_parts.activitybar.get()),
                       static_cast<Part *>(m_parts.sidebar.get()), static_cast<Part *>(m_parts.panel.get()),
                       static_cast<Part *>(m_parts.editor.get()), static_cast<Part *>(m_parts.statusbar.get())})
        m_layout->registerPart(part);
    // ADS 建好后的通栏拼装（ActivityBar | dock 容器）归 Workbench（本窗口）。
    m_layout->setDockCreatedHandler([this]() { ensureActivityShell(); });
    // 视图标题栏动作由 ViewPane 读 MenuRegistry 的 view/title 条目（Layout 摆页签时取用）。
    m_layout->setTitleActionsProvider(
        [this](QWidget *dock, const QString &pageKey) { return m_parts.viewPane->titleActions(dock, pageKey); });
    // 动作侧订阅既有 MenuRegistry 变更信号：菜单项变化时 Ribbon 部件自重建。
    if (m_menuRegistry)
        QObject::connect(m_menuRegistry, &workbench::MenuRegistry::menuChanged, this,
                         [this]() { m_parts.ribbon->refresh(); });

    // 状态栏写入面归 StatusbarPart（`IStatusbarService` 工作台内实现）。
    m_parts.statusbar->showMessage(QStringLiteral("就绪"));
    // Ribbon 上下文页签：部件不认识命令库，求值器由外壳注入。
    // 用当前上下文快照求值；上下文一改，updateCommandContext 会触发重算。
    m_parts.ribbon->setWhenEvaluator([this](const QString &when) {
        if (!m_commands)
            return true;
        return m_commands->whenExpr(when).evaluate(m_commands->contextKeyService());
    });
    // 视图标题栏动作由 ViewPane 直接读 MenuRegistry 的 view/title 条目；
    // when 作用域注入 `view`=当前 viewId，标题/图标/执行路径归命令层。
    // 工作台内三个工作台服务：读回/创建/摆放合成一份，注册进容器供模块按名取用。
    if (services)
    {
        nextpilot::plotscope::workbench::ViewRegistry *viewsRegistry = services->accessor().get(kViewRegistryId);
        if (viewsRegistry)
        {
            m_views = new ViewsService(*viewsRegistry, *this, m_commandService, m_layout.get(), m_parts.editor.get(),
                                       m_parts.sidebar.get(), m_parts.activitybar.get(), this);
            m_views->setWhenEvaluator([this](const QString &when) {
                if (!m_commands || when.isEmpty())
                    return true;
                return m_commands->whenExpr(when).evaluate(m_commands->contextKeyService());
            });
            m_editor = new EditorService(*viewsRegistry, m_layout.get(), m_parts.editor.get(), this);
            m_viewsService = m_views;
            m_editorService = m_editor;
            // Activity 声明读回面要在 rebuild 之前就位（containersIn("activitybar")）。
            m_parts.activitybar->setViewsService(m_views);
            // 读回面登记：对位基准 `serviceCollection.set(id, instance)`。
            m_serviceCollection->set(kViewsReadbackId, static_cast<IViewsService *>(m_views));
            m_serviceCollection->set(kEditorServiceId, static_cast<IEditorService *>(m_editor));
            // startup() 已按 IStatusbarService 注册过时不再重复注册；同 id 重复会被容器拒绝。
            if (!services->accessor().get(nextpilot::plotscope::workbench::kStatusbarServiceId))
                m_serviceCollection->set(kStatusbarServiceId, static_cast<IStatusbarService *>(m_statusbar));
            // 声明读回面在激活前就位：rebuild / declareViewToggleCommands 依赖它。
            setPanelReferenceContext(m_spec.defaultPanels, m_viewsService, m_editorService);
        }
    }
    // 状态栏：先接好信号，模块 onAttach（activate 内）声明状态项时即可排布（验收 7）。
    setupStatusBar();

    m_parts.activitybar->setActivatedHandler([this](const ActivityItem &spec) {
        // Activity 的侧栏切换由 ActivitybarPart 完成；这里只处理"要打开哪个中央面板"。
        // 中央编辑器引用不在 ActivityItem 里：按容器 id 从 ActivitybarPart 读回
        // ContributedViewContainer（装配期绑定），工作台只透传不解析 uri；
        // 同 ref 已开时 EditorService 簿记置前复用。
        const auto binding = m_parts.activitybar->activityBinding(spec.id);
        if (!binding.centralEditor.isEmpty() && m_editorService->openEditor(binding.centralEditor, binding.centralRef))
        {
            // 请求成功即已置前；没有额外业务动作。
        }
        // Activity 的 panelTypes 是数据驱动的落区声明：点 Activity 时按声明打开面板，
        // 不在这里按 id 写业务分支（diagnostics 之前就是靠特判才亮）。
        if (m_viewsService)
            for (const QString &panelId : binding.panelTypes)
                m_viewsService->openView(panelId);
    });

    // 报告导出的 viewAction "report.export" 由 report 模块呈现层注册（装配层
    // installReportExport）；外壳零业务 include。脚本与 Ribbon 按钮共用该入口。

    // 2) ribbon（SARibbon）——结构层交给第三方，绑定器只提供插槽数据
    //
    // SARibbonMainWindow 已经在构造时把 ribbon 条装进了 menuWidget 槽
    // （见 setRibbonBar），这里只把它的**样式**调成我们要的样子，
    // 并把同一个对象交给绑定器去填内容。
    m_parts.ribbon->createRibbon(ribbonBar());

    // 2.1) 主题管理（系统级 GUI 能力，生命周期归宿主）。
    //    WorkbenchThemeService 实现 IThemeService，只产出 token/色/palette 并发 themeChanged；
    //    SARibbon/ADS 选择器归 TitlebarPart/Layout，它们订阅后各自套用——守
    //    ARCHITECTURE §7"绑定器是唯一知道 SARibbon/ADS 的地方"。
    if (services)
        m_serviceCollection->set(kThemeServiceId, static_cast<IThemeService *>(m_theme));
    refreshThemeTokens();
    QObject::connect(m_theme, &WorkbenchThemeService::themeChanged, this, [this](WorkbenchThemeService::Theme) {
        m_parts.ribbon->applyTheme(*m_theme);
        m_layout->applyDockTheme(*m_theme);
        // 换肤后把语义色重推一遍：绘制路径读的是这份表，
        // 不重推就会停在旧主题的实色上（验收 8 的消费面）。
        refreshThemeTokens();
    });
    m_theme->applyCurrent(); // 把 settings 里的初始值落到全局 QSS 与 ribbon
    m_commandService->registerCommand(QStringLiteral("theme.set"), [this](const QVariantMap &args) {
        const QString name = args.value(QStringLiteral("theme"), QStringLiteral("light")).toString();
        m_theme->setTheme(name == QStringLiteral("dark") ? WorkbenchThemeService::Theme::Dark
                                                         : WorkbenchThemeService::Theme::Light);
        return Result<QVariant>(m_theme->currentName());
    });
    m_commandService->registerCommand(QStringLiteral("theme.toggle"), [this](const QVariantMap &) {
        m_theme->toggle();
        return Result<QVariant>(m_theme->currentName());
    });
    m_commandService->registerCommand(QStringLiteral("theme.get"),
                                      [this](const QVariantMap &) { return Result<QVariant>(m_theme->currentName()); });

    // 2.2) 「文件 → 设置」= 工作台内置 Settings editor 页签（非模态对话框）。
    //   preferences.open 只转派到 workbench.action.openSettings，最终执行体唯一。
    m_commandService->registerCommand(QStringLiteral("preferences.open"), [this](const QVariantMap &args) {
        return m_commandService->executeCommand(QStringLiteral("workbench.action.openSettings"), args);
    });

    // 3) 装模块（GUI 模式：会调用 onAttach，模块可自带界面入口）
    if (m_extensionService)
        m_extensionService->activateByEvent(QStringLiteral("onStartupFinished"), QStringList());

    // 扩展 contributes 由装配层在 activate 时灌入，工作台只读。
    // 灌回后由工作台重建一次 ribbon 与 ActivityBar——原声明灌回尾部的
    // rebuild 调用随之搬家，工作台在装配完成点统一重建（幂等）。
    declareViewToggleCommands(); // 视图页开关动作：按已声明视图动态注册（无业务字面量）
    m_parts.ribbon->refresh();
    m_parts.activitybar->rebuild();

    // 3.0a) 面板引用启动期校验（验收 4）：两源（A2d 第②步后：Activity panelTypes、
    // centralPanel / 产品 defaultPanels）必须命中声明面——views 声明
    // （viewsContainers/views，IViewsService 读回）∪ customEditors 声明
    // （IEditorService::customEditors() 读回；A2d 第⑤步起这是全部命中面）。
    // binder 只收集，这里统一进 Workbench error 诊断 + stderr，同一问题不打两遍；
    // 不 abort。缺失列表由 test_gui 断言为空。
    m_panelReferenceIssues = missingPanelTypes();
    for (const QString &entry : m_panelReferenceIssues)
    {
        appendMessage(QStringLiteral("error"), QStringLiteral("panel-ref"),
                      QStringLiteral("[panelTypes] 未命中声明面: %1").arg(entry));
        fprintf(stderr, "[panelTypes] 未命中声明面: %s\n", entry.toUtf8().constData());
    }

    // 3.0-) 模块 onAttach 已完成声明，把模块贡献的语义色合并进主题（验收 8）。
    refreshThemeTokens();

    // 3.0) 默认面板布局：清单来自产品 spec（完整产品 / 空工作台各一份）。
    // A2c 收工：12 个业务面板注册点全部迁 views 声明（owner data/plot/script/
    // automotive），工作台内置 5 点早已迁（A2b 第②步）——defaultPanels 全走 openView，
    // 落区由 viewsContainers[].area 决定（A2d：旧打开入口接口本体与旧工厂类型
    // 已随旧契约删除；placement.location 字段本卡删除）。
    for (const auto &placement : m_spec.defaultPanels)
    {
        if (placement.viewId.isEmpty())
            continue;
        QWidget *panel = m_viewsService->openView(placement.viewId);
        if (panel && placement.raiseAfter)
            m_layout->focusPanel(panel);
    }

    // 3.0c) Problems 不再挂 Activity Bar；warn/error 后续由状态栏承接。

    // 3.1) ribbon 动作 -> 意图：外工作台只把动作 id 交出去，不解释语义。
    //
    // 意图由 CommandService 执行（命令表与系统命令同一入口），
    // 于是 GUI 点击与 CLI/脚本执行走**同一条意图路径**。
    // 动作 → 命令 → 对话框启动器 → 视图动作/意图，四段都是通用路由：
    // 工作台不认识任何模块 id，执行面与交互面都由 owner 自己注册。
    const auto dispatcher = [this](const QString &actionId, const QString &commandId, const QString &actionData) {
        // 1) 动作 = 命令（VSCode 口径）：owner 注册了同名 handler 就执行。
        if (m_commands && m_commands->hasHandler(actionId))
        {
            QVariantMap args;
            if (!actionData.isEmpty())
                args.insert(QStringLiteral("data"), actionData);
            QVariant value;
            Result<QVariant> result(value);
            QString error;
            if (m_commands->executeById(actionId, args, &result, &error) && !result)
                m_parts.statusbar->showMessage(QStringLiteral("动作失败: %1").arg(result.error().message));
            return;
        }
        // 2) 模块呈现层的对话框启动器（按 id 触发；未注册即未命中）。
        if (m_dialogLauncher && m_dialogLauncher(actionId))
            return;
        // 3) 视图动作：动作声明的 data 摊成参数；视图未注册再退回 commandId 意图。
        QVariantMap params;
        if (!actionData.isEmpty())
        {
            QJsonParseError perr;
            const QJsonDocument doc = QJsonDocument::fromJson(actionData.toUtf8(), &perr);
            if (perr.error == QJsonParseError::NoError && doc.isObject())
            {
                const QJsonObject obj = doc.object();
                for (auto it = obj.begin(); it != obj.end(); ++it)
                    params.insert(it.key(), it.value().toVariant());
            }
            else
                params.insert(QStringLiteral("application"), actionData);
        }
        // 空壳没有业务视图动作；动作到命令/意图为止，视图注册由扩展接回。
        if (commandId.isEmpty()) // 纯占位动作：没有意图可发，明确提示而非发空 op
        {
            m_parts.statusbar->showMessage(QStringLiteral("动作未声明意图: %1").arg(actionId));
            return;
        }
        const Result<QVariant> r = m_commandService->executeCommand(commandId, params);
        if (!r)
            m_parts.statusbar->showMessage(QStringLiteral("动作失败: %1").arg(r.error().message));
    };
    m_dispatch = dispatcher;
    m_parts.ribbon->setCommandDispatcher(dispatcher);

    // 4) ribbon 重建：把工具箱的 UI 贡献 + 模块的本地入口一起渲染出来
    m_parts.ribbon->refresh();

    // 5) 命令层：统一命令、命令面板与键位（依赖 ribbon 动作已建好）
    buildCommandLayer();
    // 命令注册表注入视图标题栏部件：标题/图标/执行路径走命令层。
    m_parts.viewPane->setCommandsRegistry(m_commands);

    // 6) 恢复上次的窗口状态（首次运行则安全跳过）
    restoreState();
}

void Workbench::closeEvent(QCloseEvent *event)
{
    // 关闭路径统一落盘运行态：storage flush + settings flush（对位官方 onWillShutdown 的
    // 存储 flush 位置）。不再写 session 快照文件——VSCode 没有那种单一 hub 文件。
    saveState();
    QMainWindow::closeEvent(event);
}

void Workbench::restoreWorkspaceData()
{
    // startup.recovery 档位（落盘 app/startup.recovery，默认 layout）：
    //   off    什么都不恢复；
    //   layout 只还原布局与条目，不读数据——启动不被大文件拖住；
    //   full   layout + 真正摄取（data.workspace.restore）。
    // 条目/布局的恢复在 restoreState（storage）；这里只管"要不要真的把数据读回来"。
    const QString mode = configuration()
                             .scopedValue(nextpilot::plotscope::configuration::ConfigurationScope::Application,
                                          QStringLiteral("startup.recovery"), QStringLiteral("layout"))
                             .toString();
    if (mode != QStringLiteral("full") || !m_workspaceDataRestorer)
        return;
    // 流式源在任何档位都只保留条目：连流要用户显式放行，恢复里不自动连。
    m_workspaceDataRestorer();
}

void Workbench::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);

    // 首次显示后按真实宽度重建 ribbon 内容。
    //
    // SARibbon 把面板按 ribbon 的当时宽度算几何：窗口显示前 ribbon 还没被
    // QMainWindow 布局，宽度是 QWidget 默认的 100px，所以内容全挤在
    // 左侧一小块里；窗口拉宽后 SARibbon 也不会自动重排（它只在窗口
    // **激活**时重排，而激活事件要么早于内容填充、要么在无显示环境里
    // 根本不存在）。
    //
    // 所以：内容先按"有什么"建好（插槽数据驱动），几何在窗口拿到真实
    // 宽度之后再重算一次。
    if (!m_ribbonLaidOut)
    {
        m_ribbonLaidOut = true;
        m_parts.ribbon->refresh();
        // ribbon 页签：构造期只登记了目标页（那时页签栏没就位，切了也落空），
        // 这里窗口已显示、内容已按真实宽度重建，才真正切过去。
        m_parts.ribbon->applyPendingRibbonPage();
        // ribbing 重排之后窗口才有真实宽度：同一帧末把 dock 比例定下来
        // （左右收窄、中央拿大头），之后不再干预以保留用户拖动。
        QTimer::singleShot(300, this, [this]() {
            // 侧栏宽度必须等 ADS 的水平 splitter 真正就位后再拉；启动早期
            // setWidth 只能记区域尺寸，直接改 splitter 会因 sizes 为空而落空。
            const QVariant sideWidth =
                configuration().scopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.sideBar.width"));
            if (sideWidth.isValid())
                m_parts.sidebar->setWidth(sideWidth.toInt());
            // 有上次保存的布局就尊重它：adsLayout 已恢复，比例在里面；此时再套
            // 默认 72:28 会把用户上次拖动的比例抹掉。只有首次运行才用默认比例。
            if (!hasSavedState())
                m_layout->applyProportions(m_parts.editor.get());
            // 兜底再试一次 ribbon 页：首帧里页签栏偶尔还没完成布局，
            // 前面那次可能没切成（切成功则这里是空操作）。
            m_parts.ribbon->applyPendingRibbonPage();
            // 启动置前只认产品声明的 raiseAfter——不再按业务标题猜默认面板。
            // 未标 raiseAfter 的视图由 owner 自己的 openView 决定是否置前。
            QString startupViewId;
            for (const product::ProductPanelPlacement &placement : m_spec.defaultPanels)
                if (placement.raiseAfter && !placement.viewId.isEmpty())
                {
                    startupViewId = placement.viewId;
                    break;
                }
            if (!startupViewId.isEmpty())
                m_layout->focusByViewId(startupViewId);
        });
    }
    // 首次显示后才恢复数据现场：此时各面板（含画布工作区）已创建，restore 才有落点。
    // 只跑一次——重新显示窗口不该二次恢复，把用户当前的操作覆盖回去。
    if (!m_sessionRestored)
    {
        m_sessionRestored = true;
        restoreWorkspaceData();
    }
}

void Workbench::applyWorkspaceUiConfig()
{
    if (!m_commandService)
        return;
    auto &settings = configuration();

    const QVariant order = settings.scopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.activityBar.order"));
    if (order.isValid())
        m_parts.activitybar->setOrder(order.toStringList());
    m_parts.activitybar->rebuild();

    const QVariant activityVisible =
        settings.scopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.activityBar.visible"));
    if (activityVisible.isValid())
        m_parts.activitybar->setBarVisible(activityVisible.toBool());

    const QVariant sideVisible =
        settings.scopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.sideBar.visible"));
    if (sideVisible.isValid())
        m_parts.sidebar->setVisible(sideVisible.toBool());

    const QVariant sideWidth = settings.scopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.sideBar.width"));
    if (sideWidth.isValid())
        m_parts.sidebar->setWidth(sideWidth.toInt());
}

void Workbench::saveWorkspaceUiConfig()
{
    if (!m_commandService)
        return;
    auto &settings = configuration();
    settings.setScopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.activityBar.order"),
                            m_parts.activitybar->activityIds());
    settings.setScopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.activityBar.visible"),
                            m_parts.activitybar->barVisible());
    settings.setScopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.sideBar.visible"),
                            m_parts.sidebar->visible());
    settings.setScopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.sideBar.width"),
                            m_parts.sidebar->width());
    saveKeybindingConfig();
}

void Workbench::refreshThemeTokens()
{
    if (!m_theme)
        return;
    // 扩展 token 全集（包 token 优先、模块 token 兜底、按 id 去重）经 IThemeTokensService
    // 一次取齐（裁定 52441633 §三），工作台不再自己合并两路来源。
    if (m_themeTokensService)
        m_theme->setExtensionTokens(m_themeTokensService->tokens());

    // 语义色的消费由**画布自己**完成（验收 8）：AxesView::applyPalette 里
    // 从 WorkbenchThemeService 取已声明 token 的实色，注入本画布的 Axes；
    // 主题切换会改 palette → PaletteChange → applyPalette，自动重推。
    // 工作台不持有跨画布的全局色表（原先那份进程级表已撤），避免多窗口/多产品串色。
}

void Workbench::toggleSideBar()
{
    const bool visible = m_parts.sidebar->toggle();
    m_parts.statusbar->showMessage(visible ? QStringLiteral("侧栏已显示") : QStringLiteral("侧栏已隐藏"));
}

void Workbench::buildCommandLayer()
{
    if (m_commands || !m_commandService)
        return;

    // 唯一命令表来自 CommandService（组合根持有）；工作台只借用，不另建。
    m_commands = &m_commandService->registry();

    // 命令自己带 handler（VSCode 口径）：shell 动作在 registerShellCommands()
    // 按声明挂路由，模块命令由模块 onAttach 时注册，意图统一走 CommandService。

    // 工作台 UI 动作的声明在 actions/contributes（provider=app.shell），
    // 这里不再维护 op 清单；registerShellCommands() 按声明统一挂路由。

    // 命令接缝注入上下文：模块呈现层（右键/标题栏/设置页）没法反向依赖外壳，
    // 由外壳把"执行"与"when 求值"两个能力挂到 Workbench 上。
    // extra 键只参与本次求值：item.* 是 View 作用域，不进全局上下文。
    setCommandHooks(
        [this](const QString &id, QString *error) { return m_commands ? m_commands->execute(id, error) : false; },
        [this](const QString &when, const QHash<QString, QVariant> &extra) {
            if (!m_commands)
                return false;
            return m_commands->whenExpr(when).evaluate(m_commands->contextKeyService().createOverlay(extra));
        });
    m_keybindings = std::make_unique<KeybindingsRegistry>();
    QObject::connect(qApp, &QApplication::focusChanged, this,
                     [this](QWidget *, QWidget *) { updateEditorMultiTabContext(); });

    m_commandPalette = new CommandPalette(this);
    m_commandPalette->setActivationHandler([this](const QString &) {
        // MRU 与关闭由 Palette 自己维护；这里留作后续埋点。
    });
    // 快速访问 provider（对位 VSCode IQuickAccessProvider）：三个模式共用同一面板。
    // provide 回调实时取数，避免行数/命令列表变化后候选过期。
    m_defaultProvider =
        std::make_unique<LambdaQuickAccessProvider>(QString(), QStringLiteral("快速切换编辑器、面板或 Activity…"),
                                                    [this](const QString &) { return buildQuickItems(); });
    m_commandsProvider =
        std::make_unique<LambdaQuickAccessProvider>(QStringLiteral(">"), QStringLiteral("输入命令名或关键字…"),
                                                    [this](const QString &) { return buildCommandItems(); });
    m_gotoProvider =
        std::make_unique<LambdaQuickAccessProvider>(QStringLiteral(":"), QStringLiteral("输入行号，如 42"),
                                                    [this](const QString &query) { return buildLineItems(query); });
    m_symbolsProvider =
        std::make_unique<LambdaQuickAccessProvider>(QStringLiteral("@"), QStringLiteral("输入符号名，如 setupUi"),
                                                    [this](const QString &query) { return buildSymbolItems(query); });
    m_filesProvider =
        std::make_unique<LambdaQuickAccessProvider>(QStringLiteral("%"), QStringLiteral("输入文件名搜索工作区文件"),
                                                    [this](const QString &query) { return buildFileItems(query); });
    m_commandPalette->registerProvider(m_defaultProvider.get());
    m_commandPalette->registerProvider(m_commandsProvider.get());
    m_commandPalette->registerProvider(m_gotoProvider.get());
    m_commandPalette->registerProvider(m_symbolsProvider.get());
    m_commandPalette->registerProvider(m_filesProvider.get());

    registerContributionCommands();
    registerShellCommands();

    struct DefaultBinding
    {
        const char *id;
        const char *sequence;
        const char *when;
    };
    static const DefaultBinding kDefaults[] = {
        {"palette.show", "Ctrl+Shift+P", ""},
        {"quick.switch", "Ctrl+P", ""},
        {"view.toggleSideBar", "Ctrl+B", ""},
        {"view.toggleAuxZone", "Ctrl+Alt+B", ""},
        {"view.togglePanel", "Ctrl+J", ""},
        {"editor.next", "Ctrl+Tab", "editor.multiTab"},
        {"editor.close", "Ctrl+W", "editor.closable"},
        {"editor.split", "Ctrl+\\", ""},
    };
    for (const DefaultBinding &binding : kDefaults)
        m_keybindings->setDefault(QString::fromLatin1(binding.id), QString::fromLatin1(binding.sequence),
                                  QString::fromLatin1(binding.when));

    const QStringList activities = m_parts.activitybar->activityIds();
    for (int i = 0; i < activities.size() && i < 9; ++i)
        m_keybindings->setDefault(QStringLiteral("activity.activate.%1").arg(activities.at(i)),
                                  QStringLiteral("Ctrl+%1").arg(i + 1));

    applyKeybindingConfig();
    rebuildKeybindingActions();
    qApp->installEventFilter(this);
}

bool Workbench::runShellAction(const QString &op, QString *error)
{
    // shell 命令 op → GUI 动作的集中分派（D7：命令层无代码，这里是工作台的 UI 实现）。
    if (op == QStringLiteral("palette.show"))
    {
        showCommandPalette();
        return true;
    }
    if (op == QStringLiteral("quick.switch"))
    {
        showQuickSwitch();
        return true;
    }
    if (op == QStringLiteral("view.toggleSideBar"))
    {
        toggleSideBar();
        return true;
    }
    if (op == QStringLiteral("view.toggleAuxZone"))
    {
        if (m_parts.panel->toggleAuxZone())
            m_parts.statusbar->showMessage(m_parts.panel->auxZoneVisible() ? QStringLiteral("辅助栏已显示")
                                                                           : QStringLiteral("辅助栏已隐藏"));
        return true;
    }
    if (op == QStringLiteral("view.togglePanel"))
    {
        // 空壳首次 Ctrl+J：底部还没任何页签时，先把 Output/Problems 建出来再显示，
        // 否则 toggleBottomPanel 找不到 dock，快捷键表现为“没反应”。
        if (!m_layout->pageDock(QStringLiteral("workbench.panel.output")) &&
            !m_layout->pageDock(QStringLiteral("diagnostics")))
        {
            if (!m_viewsService)
                return false;
            m_viewsService->openView(QStringLiteral("workbench.panel.output"));
            QWidget *problems = m_viewsService->openView(QStringLiteral("diagnostics"));
            if (problems)
            {
                setDockPageVisible(QStringLiteral("diagnostics"), true);
                m_layout->focusPanel(problems);
            }
            m_parts.statusbar->showMessage(QStringLiteral("底部面板已显示"));
            return true;
        }
        if (m_parts.panel->toggleBottomPanel())
            m_parts.statusbar->showMessage(m_parts.panel->bottomPanelVisible() ? QStringLiteral("底部面板已显示")
                                                                               : QStringLiteral("底部面板已隐藏"));
        return true;
    }
    if (op == QStringLiteral("editor.next"))
    {
        const int count = m_parts.editor->widgets().size();
        if (count <= 0)
            return true;
        const int current = qMax(0, m_parts.editor->currentIndex());
        m_parts.editor->activateIndex((current + 1) % count);
        return true;
    }
    if (op == QStringLiteral("editor.close"))
    {
        if (!m_parts.editor->closeCurrent())
            m_parts.statusbar->showMessage(QStringLiteral("当前页签不可关闭"));
        return true;
    }
    if (op == QStringLiteral("editor.split"))
    {
        if (!m_parts.editor->splitGroup())
            m_parts.statusbar->showMessage(QStringLiteral("当前无法拆分编辑器组"));
        return true;
    }
    if (op == QStringLiteral("preferences.keybindings"))
    {
        openKeybindingDialog();
        return true;
    }
    if (op.startsWith(QStringLiteral("activity.activate.")))
    {
        const QString activityId = op.mid(QStringLiteral("activity.activate.").size());
        m_parts.activitybar->activate(activityId);
        return true;
    }
    // 面板页开关：view.toggleDock.<pageKey>（工作台自己生成的 id 命名空间）。
    if (op.startsWith(QStringLiteral("view.toggleDock.")))
    {
        const QString pageKey = op.mid(QStringLiteral("view.toggleDock.").size());
        // Ribbon/命令面板点“输出/问题”：页签尚未创建时按 openView 现开，
        // 不能只对已存在的 dock 做显隐（否则空壳里点问题只会提示“尚未创建”）。
        if (!m_layout->pageDock(pageKey))
        {
            QWidget *panel = m_viewsService ? m_viewsService->openView(pageKey) : nullptr;
            if (!panel)
            {
                m_parts.statusbar->showMessage(QStringLiteral("面板 %1 打开失败").arg(pageKey));
                return true;
            }
            setDockPageVisible(pageKey, true);
            m_layout->focusPanel(panel);
            m_parts.statusbar->showMessage(
                QStringLiteral("面板 %1: %2").arg(m_layout->pageTitle(pageKey), QStringLiteral("显示")));
            return true;
        }
        const bool nowVisible = !m_layout->isPageVisible(pageKey);
        if (setDockPageVisible(pageKey, nowVisible))
            m_parts.statusbar->showMessage(
                QStringLiteral("面板 %1: %2")
                    .arg(m_layout->pageTitle(pageKey), nowVisible ? QStringLiteral("显示") : QStringLiteral("隐藏")));
        else
            m_parts.statusbar->showMessage(QStringLiteral("面板 %1 尚未创建").arg(pageKey));
        return true;
    }
    if (op == QStringLiteral("file.screenshot"))
    {
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("截图"), m_spec.id + QStringLiteral(".png"), QStringLiteral("PNG 图片 (*.png)"));
        if (!path.isEmpty())
            grab().save(path);
        return true;
    }
    if (op == QStringLiteral("file.exportSettings"))
    {
        const QString path =
            QFileDialog::getSaveFileName(this, QStringLiteral("导出设置"), m_spec.id + QStringLiteral("-settings.json"),
                                         QStringLiteral("JSON (*.json)"));
        if (path.isEmpty())
            return true;
        QJsonObject root;
        const QStringList keys = configuration().keys();
        for (const QString &k : keys)
            root.insert(k, QJsonValue::fromVariant(configuration().value(k)));
        QFile f(path);
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate) &&
            f.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) > 0)
            m_parts.statusbar->showMessage(QStringLiteral("设置已导出: %1").arg(QFileInfo(path).fileName()));
        else
            m_parts.statusbar->showMessage(QStringLiteral("导出设置失败"));
        return true;
    }
    if (op == QStringLiteral("help.about"))
    {
        // 身份文案走 ProductConfiguration（19a/19b）：工作台只拼装，不写死产品名或业务用途描述。
        const QString aboutName = m_spec.displayName;
        const QString aboutVersion = m_spec.version.isEmpty() ? QString() : QStringLiteral(" v%1").arg(m_spec.version);
        const QString purpose = m_spec.aboutText.isEmpty() ? QString() : QStringLiteral(" — ") + m_spec.aboutText;
        QMessageBox::about(this, tr("关于 %1").arg(aboutName), aboutName + aboutVersion + purpose);
        return true;
    }
    if (op == QStringLiteral("file.saveLayout") || op == QStringLiteral("layout.save"))
    {
        saveState();
        m_parts.statusbar->showMessage(QStringLiteral("布局已保存"));
        return true;
    }
    // layout.import 是旧 action 的 op：键位已迁移，旧产品 spec 仍可能直接发它。
    if (op == QStringLiteral("layout.restore") || op == QStringLiteral("layout.import"))
    {
        restoreState();
        m_parts.statusbar->showMessage(QStringLiteral("布局已恢复"));
        return true;
    }
    if (error)
        *error = QStringLiteral("未知 shell 命令: %1").arg(op);
    return false;
}

void Workbench::setupStatusBar()
{
    // 状态栏本体由 QMainWindow 懒建；条目与排布归 StatusbarPart，
    // 真源是 Workbench::StatusbarService（VSCode: StatusbarPart 持 entry，服务只写）。
    m_parts.statusbar->attach(statusBar());
    m_parts.statusbar->setWhenEvaluator([this](const QString &when) {
        if (!m_commands || when.isEmpty())
            return true;
        return m_commands->whenExpr(when).evaluate(m_commands->contextKeyService());
    });
    m_parts.statusbar->watch(&statusbarService());
}

void Workbench::registerContributionCommands()
{
    QSet<QString> seen;
    int added = 0;
    if (!m_extensionService || !m_menuRegistry)
        return;
    const auto extensions = m_extensionService->getExtensions();
    for (const auto &page : nextpilot::plotscope::workbench::ribbonPagesOf(extensions))
    {
        const auto groups = nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, page.id);
        const QList<nextpilot::plotscope::workbench::IMenuItem> items =
            m_menuRegistry->getMenuItems(nextpilot::plotscope::workbench::MenuId::menubar(page.id));
        for (const auto &group : groups)
        {
            for (const nextpilot::plotscope::workbench::IMenuItem &item : items)
            {
                if (item.group != group.id)
                    continue;
                const QString id = item.command;
                if (id.isEmpty() || seen.contains(id))
                    continue;
                seen.insert(id);
                // 元数据由安装器在写菜单项时同步登记；这里只做去重计数。
                if (m_commands->getCommandMetadata(id))
                    ++added;
            }
        }
    }
    fprintf(stdout, "[cmd] 注册动作命令 %d 条\n", added);
}

void Workbench::registerShellCommands()
{
    if (!m_commands)
        return;

    // 命令声明归 actions/contributes（provider=app.shell）；工作台只按 id 挂路由：
    // 不在这里维护命令 id/标题/分类表，避免第二份事实源。
    auto route = [this](const QString &commandId) {
        using nextpilot::plotscope::foundation::Result;
        m_commands->registerCommand(commandId, [this, commandId](const QVariantMap &) {
            QString error;
            if (runShellAction(commandId, &error))
                return Result<QVariant>(QVariant(true));
            return Result<QVariant>(nextpilot::plotscope::foundation::fail(
                QStringLiteral("E_COMMAND_FAILED"), error.isEmpty() ? QStringLiteral("shell 命令执行失败") : error));
        });
    };

    for (const CommandMetadata &command : m_commands->commandMetadata())
    {
        if (command.provider != QStringLiteral("app.shell") || m_commands->contains(command.id))
            continue;
        route(command.id);
    }

    // activity.activate.* 是数据驱动的动态命令：声明与路由都按当前 Activity 清单生成。
    const QStringList activities = m_parts.activitybar->activityIds();
    for (const QString &activityId : activities)
    {
        const ActivityItem spec = m_parts.activitybar->activitySpec(activityId);
        const QString label = spec.id.isEmpty() ? activityId : spec.label;
        const QString id = QStringLiteral("activity.activate.%1").arg(activityId);
        if (m_commands->contains(id))
            continue;
        CommandMetadata command;
        command.id = id;
        command.title = QStringLiteral("转到 %1").arg(label);
        command.category = QStringLiteral("导航");
        command.provider = QStringLiteral("app.shell");
        (void)m_commands->addCommandMetadata(command);
        route(id);
    }
}

bool Workbench::hasFocusedMultiTabEditor() const
{
    return m_parts.editor->isMultiTabAtFocus(QApplication::focusWidget());
}

void Workbench::updateEditorMultiTabContext()
{
    if (!m_commands || !m_parts.editor)
        return;
    commands::ContextKeyService &keys = m_commands->contextKeyService();
    const bool multiTab = hasFocusedMultiTabEditor();
    const bool closable = m_parts.editor->hasClosableTab();
    if (kEditorMultiTab.getValue(keys) != multiTab)
        kEditorMultiTab.setValue(keys, multiTab);
    if (kEditorClosable.getValue(keys) != closable)
        kEditorClosable.setValue(keys, closable);
}

void Workbench::updateCommandContext()
{
    if (!m_commands)
        return;
    // 键由 owner 声明（RawContextKey），写入工作台共享的上下文键服务。
    commands::ContextKeyService &keys = m_commands->contextKeyService();
    kActivityActive.setValue(keys, m_parts.activitybar->activeActivity());
    kEditorActive.setValue(keys, m_parts.editor->currentTitle());
    updateEditorMultiTabContext();
    // 上下文变了，Ribbon 上下文页签要跟着收起/展开（只在可见集合变化时重建）。
    m_parts.ribbon->refreshWhenVisible();
    // statuses.when 也按同一上下文快照重算；视图读取面每次 openView 时再求值。
    m_parts.statusbar->refreshVisibility();
}

QList<CommandPalette::Item> Workbench::buildCommandItems()
{
    QList<CommandPalette::Item> items;
    if (!m_commands || !m_keybindings)
        return items;

    QHash<QString, QStringList> conflicts;
    for (const KeybindingConflict &conflict : m_keybindings->conflicts())
        for (const QString &id : conflict.commandIds)
            conflicts[id] << conflict.sequence;

    const QList<CommandMetadata> metas = m_commands ? m_commands->commandMetadata() : QList<CommandMetadata>();

    // VSCode `menus.commandPalette`：扩展命令必须显式收进命令面板；
    // 工作台内置贡献（app.shell、core.settings 等）不属于任何已登记扩展，
    // 由工作台自己决定呈现，不受 manifest 过滤。
    QSet<QString> paletteIds;
    QSet<QString> extensionOwners;
    if (m_extensionService)
        for (const ExtensionDescription &extension : m_extensionService->getExtensions())
        {
            extensionOwners.insert(extension.identifier);
            for (const CommandPaletteMenuItem &item : extension.contributes.commandPalette)
                paletteIds.insert(item.command);
        }

    for (const CommandMetadata &command : metas)
    {
        if (extensionOwners.contains(command.provider) && !paletteIds.contains(command.id))
            continue;
        CommandPalette::Item item;
        item.id = command.id;
        item.title = command.title;
        item.category = command.category;
        item.keywords = command.id;
        item.shortcut = m_keybindings->sequenceFor(command.id);
        if (conflicts.contains(command.id))
            item.shortcut += QStringLiteral(" (冲突)");

        if (!command.when.isEmpty())
        {
            const commands::ContextKeyExpr when = m_commands->whenExpr(command.when);
            if (!when.evaluate(m_commands->contextKeyService()))
                item.reason = QStringLiteral("条件不满足：%1").arg(command.when);
        }
        if (item.reason.isEmpty() && command.disabledReason)
            item.reason = command.disabledReason();

        const QString id = command.id;
        item.action = [this, id]() { (void)executeCommand(id); };
        items.append(item);
    }
    return items;
}

QList<CommandPalette::Item> Workbench::buildQuickItems() const
{
    QList<CommandPalette::Item> items;

    const QList<QWidget *> central = m_parts.editor->widgets();
    const QStringList centralTitles = m_parts.editor->titles();
    for (int i = 0; i < central.size(); ++i)
    {
        CommandPalette::Item item;
        item.id = QStringLiteral("quick.editor.%1").arg(i);
        item.title = centralTitles.value(i, QStringLiteral("编辑器 %1").arg(i + 1));
        item.category = QStringLiteral("编辑器");
        item.keywords = QStringLiteral("editor central %1").arg(i);
        const int index = i;
        item.action = [this, index]() { m_parts.editor->activateIndex(index); };
        items.append(item);
    }

    const struct
    {
        nextpilot::plotscope::workbench::ViewContainerLocation location;
        const char *category;
    } kPaletteAreas[] = {
        {nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar, "左栏面板"},
        {nextpilot::plotscope::workbench::ViewContainerLocation::AuxiliaryBar, "右侧面板"},
        {nextpilot::plotscope::workbench::ViewContainerLocation::Panel, "底部面板"},
    };
    for (const auto &entry : kPaletteAreas)
    {
        const QStringList titles = m_parts.panel->panelTitles(entry.location);
        const QList<QWidget *> panels = m_parts.panel->panelWidgets(entry.location);
        const int count = qMin(titles.size(), panels.size());
        const QString regionKey = viewContainerLocationName(entry.location);
        for (int i = 0; i < count; ++i)
        {
            CommandPalette::Item item;
            item.id = QStringLiteral("quick.panel.%1.%2").arg(regionKey, QString::number(i));
            item.title = titles.at(i);
            item.category = QString::fromLatin1(entry.category);
            item.keywords = regionKey;
            QWidget *panel = panels.at(i);
            item.action = [this, panel]() { m_layout->focusPanel(panel); };
            items.append(item);
        }
    }

    for (const QString &activityId : m_parts.activitybar->activityIds())
    {
        const ActivityItem spec = m_parts.activitybar->activitySpec(activityId);
        CommandPalette::Item item;
        item.id = QStringLiteral("quick.activity.%1").arg(activityId);
        item.title = spec.id.isEmpty() ? activityId : spec.label;
        item.category = QStringLiteral("Activity");
        item.keywords = activityId;
        item.action = [this, activityId]() { m_parts.activitybar->activate(activityId); };
        items.append(item);
    }
    return items;
}

QList<CommandPalette::Item> Workbench::buildLineItems(const QString &query) const
{
    QList<CommandPalette::Item> items;
    // 解析 query 中的行号：只产一个候选，避免大文件按 blockCount 全量枚举导致候选集/UI 重建爆炸。
    bool ok = false;
    const int line = query.trimmed().toInt(&ok);
    if (!ok || line <= 0)
        return items;

    // 活动文本编辑器：按当前激活组的当前页签取；非文本编辑器（设置页等）不提供行号项。
    const QList<QWidget *> central = m_parts.editor->widgets();
    const auto index = m_parts.editor->currentIndex();
    if (index < 0 || index >= central.size())
        return items;
    // 编辑器类无 Q_OBJECT，不能用 qobject_cast；RTTI 可用，走 dynamic_cast。
    auto *editor = dynamic_cast<nextpilot::plotscope::workbench::files::AbstractTextEditor *>(central.at(index));
    if (!editor || !editor->document())
        return items;
    if (line > editor->document()->blockCount())
        return items;

    CommandPalette::Item item;
    item.id = QStringLiteral("goto.line.%1").arg(line);
    item.title = QStringLiteral("转到第 %1 行").arg(line);
    item.category = QStringLiteral("转到行");
    item.keywords = query.trimmed();
    // 实时取活动编辑器指针：候选展示到执行之间用户可能换页签，执行时再确认仍是文本编辑器。
    item.action = [this, line]() {
        const QList<QWidget *> current = m_parts.editor->widgets();
        const auto currentIndex = m_parts.editor->currentIndex();
        if (currentIndex < 0 || currentIndex >= current.size())
            return;
        auto *target =
            dynamic_cast<nextpilot::plotscope::workbench::files::AbstractTextEditor *>(current.at(currentIndex));
        if (target)
            target->revealLineInCenter(line);
    };
    items.append(item);
    return items;
}

QList<CommandPalette::Item> Workbench::buildSymbolItems(const QString &query) const
{
    Q_UNUSED(query); // 过滤与排序统一交给面板的 scoreFuzzy，这里只产出候选全集。
    QList<CommandPalette::Item> items;
    const QList<QWidget *> central = m_parts.editor->widgets();
    const auto index = m_parts.editor->currentIndex();
    if (index < 0 || index >= central.size())
        return items;
    // 活动编辑器必须是文本编辑器：设置页等不提供符号（对齐 : provider 的取法）。
    auto *editor = dynamic_cast<nextpilot::plotscope::workbench::files::AbstractTextEditor *>(central.at(index));
    if (!editor || !editor->document())
        return items;

    // 声明行正则（对位 VSCode Go to Symbol 的最小数据源）：C/C++ 类型与函数、Python/JS 顶层声明。
    // cap(1) 为符号名；函数内 static 保证 QApplication 之后再构造正则。
    static const QList<QPair<QRegularExpression, QString>> kPatterns = {
        {QRegularExpression(
             QStringLiteral(R"(^\s*(?:class|struct|enum(?:\s+class)?|union|namespace)\s+([A-Za-z_]\w*))")),
         QStringLiteral("类型")},
        {QRegularExpression(QStringLiteral(
             R"(^\s*(?:template\s*<[^>]*>\s*)?(?:[\w:<>,\s\*&]+?\s+)?([A-Za-z_]\w*)\s*\([^;{}]*\)\s*(?:const\s*)?(?:noexcept\s*)?\{)")),
         QStringLiteral("函数")},
        {QRegularExpression(QStringLiteral(R"(^\s*(?:async\s+)?def\s+([A-Za-z_]\w*))")), QStringLiteral("函数")},
        {QRegularExpression(QStringLiteral(R"(^\s*(?:export\s+)?(?:function|class)\s+([A-Za-z_]\w*))")),
         QStringLiteral("声明")},
    };

    // 上限防止超大文件扫描拖垮面板；面板 scoreFuzzy 会过滤不匹配项。
    constexpr int kMaxSymbols = 500;
    QTextBlock block = editor->document()->firstBlock();
    int line = 1;
    while (block.isValid() && items.size() < kMaxSymbols)
    {
        const QString text = block.text();
        for (const auto &entry : kPatterns)
        {
            const QRegularExpressionMatch match = entry.first.match(text);
            if (!match.hasMatch())
                continue;
            const QString name = match.captured(1);
            if (name.isEmpty())
                break;
            CommandPalette::Item item;
            item.id = QStringLiteral("symbol.%1.%2").arg(line).arg(name);
            item.title = name;
            item.category = entry.second;
            item.keywords = text.trimmed();
            // 执行时再取活动编辑器，候选展示到回车之间换页签也不失效。
            const int targetLine = line;
            item.action = [this, targetLine]() {
                const QList<QWidget *> current = m_parts.editor->widgets();
                const auto currentIndex = m_parts.editor->currentIndex();
                if (currentIndex < 0 || currentIndex >= current.size())
                    return;
                auto *target = dynamic_cast<nextpilot::plotscope::workbench::files::AbstractTextEditor *>(
                    current.at(currentIndex));
                if (target)
                    target->revealLineInCenter(targetLine);
            };
            items.append(item);
            break; // 一行只取一个符号，避免同一声明被多条正则重复收录。
        }
        block = block.next();
        ++line;
    }
    return items;
}

QList<CommandPalette::Item> Workbench::buildFileItems(const QString &query) const
{
    Q_UNUSED(query); // 过滤与排序统一交给面板的 scoreFuzzy。
    QList<CommandPalette::Item> items;
    const QString root = workspaceFolder();
    if (root.isEmpty() || !QDir(root).exists())
        return items;

    // 上限防止超大工作区遍历拖垮面板；与文件资源管理器的打开链路完全复用。
    constexpr int kMaxFiles = 500;
    // 过滤隐藏项与常见构建产物目录（对位 VSCode search.exclude 的最小态），提升候选质量、减少噪声扫描。
    static const QSet<QString> kIgnoredDirs = {QStringLiteral("build"), QStringLiteral("node_modules"),
                                               QStringLiteral("__pycache__"), QStringLiteral("venv"),
                                               QStringLiteral(".venv")};
    auto isIgnored = [](const QString &relative) {
        for (const QString &segment : relative.split(QLatin1Char('/')))
        {
            if (segment.startsWith(QLatin1Char('.')) || kIgnoredDirs.contains(segment))
                return true;
        }
        return false;
    };
    QDirIterator it(root, QDirIterator::Subdirectories);
    int scanned = 0;
    while (it.hasNext() && scanned < kMaxFiles)
    {
        const QString path = it.next();
        const QFileInfo info(path);
        if (!info.isFile())
            continue;
        const QString relative = QDir(root).relativeFilePath(path);
        if (isIgnored(relative))
            continue;
        ++scanned;
        CommandPalette::Item item;
        item.id = QStringLiteral("file.%1").arg(relative);
        item.title = info.fileName();
        item.category = QStringLiteral("文件");
        item.keywords = relative;
        // 打开逻辑逐字复用 FileExplorerView::openFile：先 editorViewTypeFor，
        // 文本 mime 回退 textEditorViewType，再经 editorService 打开。
        item.action = [this, path]() {
            const QFileInfo fileInfo(path);
            if (!fileInfo.isFile() || !m_editorService)
                return;
            const ResourceRef ref{fileInfo.absoluteFilePath(),
                                  QMimeDatabase().mimeTypeForFile(fileInfo, QMimeDatabase::MatchDefault).name(),
                                  fileInfo.fileName()};
            QString viewType = m_editorService->editorViewTypeFor(ref);
            if (viewType.isEmpty() && nextpilot::plotscope::workbench::files::TextEditorProvider::isTextMime(ref.mime))
                viewType = nextpilot::plotscope::workbench::files::textEditorViewType();
            if (!viewType.isEmpty())
                m_editorService->openEditor(viewType, ref);
        };
        items.append(item);
    }
    return items;
}

void Workbench::showCommandPalette()
{
    if (!m_commandPalette)
        return;
    updateCommandContext();
    // 对位 VSCode Ctrl+Shift+P：预填 ">" 进入命令 provider；删掉前缀回 default。
    m_commandPalette->openWithPrefix(QStringLiteral(">"));
}

void Workbench::showQuickSwitch()
{
    if (!m_commandPalette)
        return;
    updateCommandContext();
    // 对位 VSCode Ctrl+P：default provider（编辑器/面板/Activity 快速切换）。
    m_commandPalette->openWithPrefix(QString());
}

bool Workbench::executeCommand(const QString &id, QString *error)
{
    if (!m_commands)
    {
        if (error)
            *error = QStringLiteral("命令层尚未初始化");
        return false;
    }
    updateCommandContext();
    QString reason;
    if (m_menuRegistry)
    {
        const CommandMetadata *meta = m_commands->getCommandMetadata(id);
        if (meta && !meta->when.isEmpty() &&
            !m_commands->whenExpr(meta->when).evaluate(m_commands->contextKeyService()))
            reason = QStringLiteral("命令当前不可用: %1").arg(meta->when);
        if (reason.isEmpty() && meta && meta->disabledReason)
            reason = meta->disabledReason();
    }
    const bool ok = reason.isEmpty() && m_commands->execute(id, &reason);
    if (!ok && error)
        *error = reason;
    if (!ok && !reason.isEmpty())
        m_parts.statusbar->showMessage(reason);
    return ok;
}

void Workbench::openKeybindingDialog()
{
    if (!m_commands || !m_keybindings)
        return;
    auto *dialog{new KeybindingDialog(*m_commands, *m_keybindings, this)};
    dialog->setAttribute(Qt::WA_DeleteOnClose, true);
    dialog->setSaveHandler([this]() {
        saveKeybindingConfig();
        rebuildKeybindingActions();
    });
    dialog->exec();
}

void Workbench::applyKeybindingConfig()
{
    if (!m_keybindings || !m_commandService)
        return;
    const QVariant raw = configuration().scopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.keybindings"));
    QJsonObject object = QJsonDocument::fromJson(raw.toString().toUtf8()).object();
    QHash<QString, QString> overrides;
    // 旧命令 id 迁移：file.saveLayout → layout.save；file.importLayout / layout.import → layout.restore。
    // 旧配置里的键位映射到新 id；新 id 同时存在时以新 id 为准。
    static const QHash<QString, QString> kLegacyCommandIds = {
        {QStringLiteral("file.saveLayout"), QStringLiteral("layout.save")},
        {QStringLiteral("file.importLayout"), QStringLiteral("layout.restore")},
        {QStringLiteral("layout.import"), QStringLiteral("layout.restore")},
    };
    for (auto it = object.constBegin(); it != object.constEnd(); ++it)
    {
        QString id = it.key();
        const auto legacy = kLegacyCommandIds.constFind(id);
        if (legacy != kLegacyCommandIds.constEnd())
        {
            if (object.contains(legacy.value()))
                continue;
            id = legacy.value();
        }
        overrides.insert(id, it.value().toString());
    }
    m_keybindings->setOverrides(overrides);
}

void Workbench::saveKeybindingConfig()
{
    if (!m_keybindings || !m_commandService)
        return;
    QJsonObject object;
    const QHash<QString, QString> overrides = m_keybindings->overrides();
    for (auto it = overrides.constBegin(); it != overrides.constEnd(); ++it)
        object.insert(it.key(), it.value());
    configuration().setScopedValue(ConfigurationScope::Workspace, QStringLiteral("ui.keybindings"),
                                   QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact)));
}

void Workbench::rebuildKeybindingActions()
{
    if (!m_keybindings)
        return;
    auto oldActions = m_keybindingActions;
    m_keybindingActions.clear();
    for (QAction *action : oldActions)
    {
        removeAction(action);
        action->deleteLater();
    }

    QSet<QString> used;
    for (QAction *action : findChildren<QAction *>())
    {
        if (oldActions.contains(action) || action->shortcut().isEmpty())
            continue;
        used.insert(action->shortcut().toString(QKeySequence::PortableText));
    }

    const QStringList ids = m_keybindings->commandIds();
    for (const QString &id : ids)
    {
        if (!m_commands->contains(id))
            continue;
        const QString sequence = m_keybindings->sequenceFor(id);
        if (sequence.isEmpty() || KeybindingsRegistry::isChord(sequence))
            continue;
        // Ctrl+Tab / Ctrl+W 在脚本编辑器内有面板级快捷键，交给 eventFilter 分流。
        if (id == QStringLiteral("editor.next") || id == QStringLiteral("editor.close"))
            continue;
        if (used.contains(sequence))
            continue; // 冲突的第二个绑定不注册；Palette 会标“(冲突)”
        used.insert(sequence);

        auto *action = base::ActionBar::create(this, base::IAction{});
        action->setObjectName(QStringLiteral("command.action.%1").arg(id));
        action->setShortcut(QKeySequence(sequence));
        action->setShortcutContext(Qt::WindowShortcut);
        addAction(action);
        connect(action, &QAction::triggered, this, [this, id]() { (void)executeCommand(id); });
        m_keybindingActions.append(action);
    }
}

bool Workbench::eventFilter(QObject *watched, QEvent *event)
{
    Q_UNUSED(watched);
    if ((event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride) || !m_keybindings)
        return SARibbonMainWindow::eventFilter(watched, event);

    auto *key = static_cast<QKeyEvent *>(event);
    const QString sequence = QKeySequence(key->keyCombination()).toString(QKeySequence::PortableText);
    if (sequence.isEmpty())
        return SARibbonMainWindow::eventFilter(watched, event);

    // 快捷键分流只按 keybinding 的 when 求值，不看控件类名。
    updateEditorMultiTabContext();
    const QString editorNextSequence = m_keybindings->sequenceFor(QStringLiteral("editor.next"));
    const QString editorCloseSequence = m_keybindings->sequenceFor(QStringLiteral("editor.close"));
    if (editorNextSequence.isEmpty() && editorCloseSequence.isEmpty())
        return SARibbonMainWindow::eventFilter(watched, event);
    if (!m_parts.editor)
        return SARibbonMainWindow::eventFilter(watched, event);
    const bool editorNextAllowed = evaluateWhen(m_keybindings->whenFor(QStringLiteral("editor.next")));
    const bool editorCloseAllowed = evaluateWhen(m_keybindings->whenFor(QStringLiteral("editor.close")));
    const bool editorFocused = m_parts.editor->containsFocus(QApplication::focusWidget());
    const bool isEditorNext = !editorNextSequence.isEmpty() && sequence == editorNextSequence;
    const bool isEditorClose = !editorCloseSequence.isEmpty() && sequence == editorCloseSequence;

    // 快捷键系统里仍有同键 QAction，先在 ShortcutOverride 阶段接管，避免歧义吞键。
    // Ctrl+W 不可关闭时也要在编辑器焦点内接管，才能给出状态栏反馈。
    if (event->type() == QEvent::ShortcutOverride)
    {
        if ((isEditorClose && (editorCloseAllowed || editorFocused)) || (isEditorNext && editorNextAllowed))
        {
            event->accept();
            return true;
        }
        return SARibbonMainWindow::eventFilter(watched, event);
    }

    // 脚本编辑器内有多个脚本页签时，Ctrl+Tab 交给面板循环；
    // 只有一个页签或焦点不在脚本编辑器时，切中央页签。
    // Ctrl+W 在编辑器焦点内始终消费：可关闭就关，不可关闭就给状态提示；
    // 焦点不在编辑器区时不劫持，让当前控件自己处理。
    if (isEditorNext || isEditorClose)
    {
        const QString id = isEditorNext ? QStringLiteral("editor.next") : QStringLiteral("editor.close");
        const bool allowed = isEditorNext ? editorNextAllowed : editorCloseAllowed;
        if (!allowed)
        {
            if (isEditorClose && editorFocused)
            {
                // 不可关闭时不再走 runShellAction，直接在工作台层给出可见反馈，
                // 保证键盘路径与命令面板路径口径一致。
                m_parts.statusbar->showMessage(QStringLiteral("当前页签不可关闭"));
                return true;
            }
            return SARibbonMainWindow::eventFilter(watched, event);
        }
        if (m_commands->contains(id))
        {
            (void)executeCommand(id);
            return true;
        }
    }

    if (!m_pendingChordCommand.isEmpty())
    {
        const QString id = m_pendingChordCommand;
        const QStringList steps = KeybindingsRegistry::chordSteps(m_keybindings->sequenceFor(id));
        m_pendingChordCommand.clear();
        ++m_chordToken;
        if (steps.size() == 2 && steps.at(1) == sequence)
        {
            (void)executeCommand(id);
            return true;
        }
    }

    const auto bindings = m_keybindings->bindings();
    for (auto it = bindings.constBegin(); it != bindings.constEnd(); ++it)
    {
        if (!KeybindingsRegistry::isChord(it.value()))
            continue;
        const QStringList steps = KeybindingsRegistry::chordSteps(it.value());
        if (steps.size() == 2 && steps.at(0) == sequence && m_commands->contains(it.key()))
        {
            m_pendingChordCommand = it.key();
            const int token = ++m_chordToken;
            QTimer::singleShot(1500, this, [this, token]() {
                if (token == m_chordToken)
                    m_pendingChordCommand.clear();
            });
            return true;
        }
    }

    return SARibbonMainWindow::eventFilter(watched, event);
}

storage::IStorageService *Workbench::storage() const
{
    return m_services ? m_services->accessor().get(kStorageServiceId) : nullptr;
}

void Workbench::saveState()
{
    if (!m_commandService)
        return;
    if (auto *state = storage())
    {
        // 键与作用域对位官方：跨工作区的窗口态/UI 状态 → Application（官方是 PROFILE，本仓无
        // profile 概念，用 Application 表达同一语义）；工作区自己的视图布局 → Workspace。
        state->store(QStringLiteral("workbench.windowState"), captureWindowState(), StorageScope::Application);
        state->store(QStringLiteral("workbench.ribbonPage"), ribbonPage(), StorageScope::Application);
        state->store(QStringLiteral("workbench.layout"), captureWorkbenchLayout(), StorageScope::Workspace);
        state->flush(); // 退出路径统一落盘（官方 willSaveState/flush 的同一时机）。
    }
    else
    {
        warnStorageMissing();
    }
    saveWorkspaceUiConfig();
    configuration().flush();
}

void Workbench::restoreState()
{
    if (!m_commandService)
        return;
    if (auto *state = storage())
    {
        // 一次性迁移：旧版把两处混在 settings 的 window/state，搬到 storage 后删旧键。
        migrateLegacyWindowState(state);
        const QJsonObject window = state->getObject(QStringLiteral("workbench.windowState"), StorageScope::Application);
        if (!window.isEmpty())
            applyWindowState(window);
        const QJsonObject layout = state->getObject(QStringLiteral("workbench.layout"), StorageScope::Workspace);
        if (!layout.isEmpty())
            applyWorkbenchLayout(layout);
        // ribbon 页签：构造期页签栏尚未就位，只登记；首次 showEvent 再切。
        const int page =
            static_cast<int>(state->getNumber(QStringLiteral("workbench.ribbonPage"), StorageScope::Application, -1.0));
        if (page >= 0 && m_parts.ribbon->bar())
            m_parts.ribbon->setPendingPage(page);
    }
    else
    {
        warnStorageMissing();
    }
    // 首次运行也要应用 Workspace UI 配置的默认/显式值。
    applyWorkspaceUiConfig();
}

bool Workbench::hasSavedState() const
{
    if (!m_commandService)
        return false;
    auto *state = storage();
    if (!state)
        return false;
    return !state->getObject(QStringLiteral("workbench.windowState"), StorageScope::Application).isEmpty() ||
           !state->getObject(QStringLiteral("workbench.layout"), StorageScope::Workspace).isEmpty() ||
           state->getNumber(QStringLiteral("workbench.ribbonPage"), StorageScope::Application, -1.0) >= 0;
}

void Workbench::migrateLegacyWindowState(storage::IStorageService *storage)
{
    const QJsonObject legacy = configuration().json(ConfigurationScope::Workspace, QStringLiteral("window/state"));
    if (legacy.isEmpty())
        return;
    const bool empty =
        storage->getObject(QStringLiteral("workbench.windowState"), StorageScope::Application).isEmpty() &&
        storage->getObject(QStringLiteral("workbench.layout"), StorageScope::Workspace).isEmpty();
    if (empty)
    {
        // 拆到各自的键与作用域（窗口态/ribbon 页签 → Application，ADS 布局 → Workspace）。
        QJsonObject window;
        QJsonObject layout;
        int ribbonPageValue = -1;
        for (auto it = legacy.begin(); it != legacy.end(); ++it)
        {
            const QString key = it.key();
            if (key == QStringLiteral("windowGeometry") || key == QStringLiteral("windowState"))
                window.insert(key, it.value());
            else if (key == QStringLiteral("layoutVersion") || key == QStringLiteral("adsLayout"))
                layout.insert(key, it.value());
            else if (key == QStringLiteral("ribbonPage"))
                ribbonPageValue = it.value().toInt(-1);
        }
        storage->store(QStringLiteral("workbench.windowState"), window, StorageScope::Application);
        if (ribbonPageValue >= 0)
            storage->store(QStringLiteral("workbench.ribbonPage"), ribbonPageValue, StorageScope::Application);
        storage->store(QStringLiteral("workbench.layout"), layout, StorageScope::Workspace);
        storage->flush();
    }
    // 删键而不是写空对象：写 {} 会让 settings.json 留一条残键，"同一键禁止两头写"名不副实。
    configuration().removeScoped(ConfigurationScope::Workspace, QStringLiteral("window/state"));
}

void Workbench::warnStorageMissing() const
{
    if (m_storageWarned)
        return;
    m_storageWarned = true;
    qWarning().noquote() << "[workbench] storage 服务不可用，窗口状态不会落盘/恢复（装配顺序需排查）";
}

namespace {
// 停靠布局版本：4 = 左栏改为单一 ps.dock.sidebar（旧快照安全降级）。
constexpr int kDockLayoutVersion = 4;
} // namespace

void Workbench::ensureActivityShell()
{
    if (m_parts.activitybar->shellFrame() || !m_layout->dock())
        return;

    if (m_layout->dock() && centralWidget() == static_cast<QWidget *>(m_layout->dock()))
        takeCentralWidget();

    // ADS 构造时会把自身设为 QMainWindow 的 centralWidget。Activity Bar 要
    // 占据左侧全高，必须把 ADS 放进一个普通横向布局：ActivityBar | DockManager。
    // 状态栏仍由 QMainWindow 管，所以在状态栏之上、ribbon 之下的通栏布局。
    auto *shellFrame = new QWidget(this);
    shellFrame->setObjectName(QStringLiteral("ps.shellFrame"));
    m_parts.activitybar->setShellFrame(shellFrame);
    auto *row = new QHBoxLayout(shellFrame);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);

    auto *activityBar = new ActivityBar(shellFrame);
    m_parts.activitybar->attach(activityBar);
    activityBar->setVisible(m_parts.activitybar->barVisible());
    row->addWidget(activityBar, 0);
    row->addWidget(m_layout->dock(), 1);
    setCentralWidget(shellFrame);

    QObject::connect(activityBar, &ActivityBar::activityActivated, activityBar,
                     [this](const QString &id) { m_parts.activitybar->activate(id); });
    QObject::connect(activityBar, &ActivityBar::settingsRequested, activityBar,
                     [this]() { (void)m_commandService->executeCommand(QStringLiteral("preferences.open"), {}); });
    QObject::connect(
        activityBar, &ActivityBar::dockDropped, activityBar,
        [this](ads::CDockWidget *dock, const QString &activityId) { m_parts.activitybar->pinView(dock, activityId); });

    m_parts.activitybar->rebuild();
}

void Workbench::setPanelReferenceContext(const QList<product::ProductPanelPlacement> &placements,
                                         workbench::IViewsService *viewsService,
                                         workbench::IEditorService *editorService)
{
    m_layout->setPlacements(placements);
    m_viewsService = viewsService;
    m_editorService = editorService;
}

QStringList Workbench::missingPanelTypes() const
{
    using namespace nextpilot::plotscope::workbench;
    using namespace nextpilot::plotscope::product;
    QStringList missing;
    if (!m_viewsService)
        return missing;

    // 命中面（A2d）：views 声明 ∪ customEditors 声明——工作台只查接口，不直连注册表。
    // 面板引用带容器级来源：诊断能定位到具体 activity 的 panelTypes/centralEditor。
    QList<PanelReference> panelRefs;
    for (const ContributedViewContainer &container : m_viewsService->containersIn(QStringLiteral("activitybar")))
    {
        const QString base = QStringLiteral("Activity \"%1\"").arg(container.id);
        for (const QString &panelId : container.panelTypes)
            if (!panelId.isEmpty())
                panelRefs.append(PanelReference{base + QStringLiteral(" panelTypes"), panelId});
        if (!container.centralEditor.isEmpty())
            panelRefs.append(PanelReference{base + QStringLiteral(" centralEditor"), container.centralEditor});
    }
    QStringList knownViewIds;
    for (const ProductPanelPlacement &placement : m_layout->placements())
    {
        if (placement.viewId.isEmpty())
            continue;
        if (!m_viewsService->viewForId(placement.viewId).owner.isEmpty())
            knownViewIds << placement.viewId;
    }
    for (const PanelReference &ref : panelRefs)
        if (!knownViewIds.contains(ref.viewId) && !m_viewsService->viewForId(ref.viewId).owner.isEmpty())
            knownViewIds << ref.viewId;
    QStringList customEditorViewTypes;
    if (m_editorService)
        for (const ContributedCustomEditor &ce : m_editorService->customEditors())
            if (!ce.viewType.isEmpty())
                customEditorViewTypes << ce.viewType;
    for (const char *area : {"sidebar", "auxiliaryBar", "panel"})
        for (const ContributedViewContainer &c : m_viewsService->containersIn(QLatin1String(area)))
            for (const ContributedView &v : m_viewsService->viewsInContainer(c.id))
                if (!v.id.isEmpty())
                    knownViewIds << v.id;

    const auto issues = validatePanelReferences(panelRefs, m_layout->placements(), knownViewIds, customEditorViewTypes);
    for (const PanelReferenceIssue &issue : issues)
        missing << QStringLiteral("%1:%2").arg(issue.source, issue.type);
    return missing;
}

bool Workbench::setDockPageVisible(const QString &pageKey, bool visible)
{
    // 打开左栏页签且不属于当前 Activity 时，先切 Activity（与用户点图标同口径）。
    if (visible && m_parts.sidebar->isLeftPage(pageKey))
    {
        const QString activity = m_parts.activitybar->activityForPanel(pageKey);
        if (!activity.isEmpty() && activity != m_parts.activitybar->activeActivity())
            m_parts.activitybar->activate(activity);
    }
    return m_layout->setPageVisible(pageKey, visible);
}

bool Workbench::dispatchAction(const QString &actionId, const QString &commandId, const QString &data)
{
    // ribbon 上有同名按钮时走同一条 QAction 路径；纯 op 动作直接进意图调度。
    if (m_parts.ribbon->triggerAction(actionId))
        return true;
    if (!m_dispatch || commandId.isEmpty())
        return false;
    m_dispatch(actionId, commandId, data);
    return true;
}

QJsonObject Workbench::captureWindowState()
{
    // 窗口几何：只描述"结果长什么样"，不含任何操作序列。
    QJsonObject state;
    state.insert(QStringLiteral("windowGeometry"), QString::fromLatin1(saveGeometry().toBase64()));
    state.insert(QStringLiteral("windowState"), QString::fromLatin1(QMainWindow::saveState().toBase64()));
    return state;
}

QJsonObject Workbench::captureWorkbenchLayout()
{
    QJsonObject state;
    state.insert(QStringLiteral("layoutVersion"), kDockLayoutVersion);
    state.insert(QStringLiteral("adsLayout"), QString::fromLatin1(m_layout->saveState().toBase64()));
    return state;
}

int Workbench::ribbonPage() const
{
    // 读控件真实下标，不读缓存字段——用户点页签时没有回写缓存。
    return m_parts.ribbon->bar() ? m_parts.ribbon->bar()->currentIndex() : m_parts.ribbon->currentPage();
}

void Workbench::applyWindowState(const QJsonObject &state)
{
    const QString geom = state.value(QStringLiteral("windowGeometry")).toString();
    if (!geom.isEmpty())
        restoreGeometry(QByteArray::fromBase64(geom.toLatin1()));
    const QString ws = state.value(QStringLiteral("windowState")).toString();
    if (!ws.isEmpty())
        QMainWindow::restoreState(QByteArray::fromBase64(ws.toLatin1()));
}

void Workbench::applyWorkbenchLayout(const QJsonObject &state)
{
    // ADS 布局：缺失或版本不符时安全降级（保持当前默认布局）。
    const int layoutVersion = state.value(QStringLiteral("layoutVersion")).toInt(0);
    const QString ads = state.value(QStringLiteral("adsLayout")).toString();
    if (layoutVersion >= kDockLayoutVersion && !ads.isEmpty())
        m_layout->restoreState(QByteArray::fromBase64(ads.toLatin1()));
}

void Workbench::appendMessage(const QString &level, const QString &source, const QString &text, const QString &locator)
{
    m_log->append(level, source, text, locator);
    Q_EMIT messageAppended(level, source, text, locator);
}

void Workbench::setCommandHooks(std::function<bool(const QString &, QString *)> invoke,
                                std::function<bool(const QString &, const QHash<QString, QVariant> &)> when)
{
    m_invokeCommand = std::move(invoke);
    m_evalWhen = std::move(when);
}

bool Workbench::invokeCommand(const QString &commandId, QString *error) const
{
    if (!m_invokeCommand)
    {
        if (error)
            *error = QStringLiteral("命令层未接入");
        return false;
    }
    return m_invokeCommand(commandId, error);
}

bool Workbench::evaluateWhen(const QString &when, const QHash<QString, QVariant> &extra) const
{
    if (when.isEmpty())
        return true;
    return m_evalWhen ? m_evalWhen(when, extra) : false;
}

Workbench::ContributionDump Workbench::contributionDump() const
{
    ContributionDump out;
    auto isShellOwner = [](const QString &owner) {
        return owner == QStringLiteral("app.skeleton") || owner.startsWith(QStringLiteral("core."));
    };
    if (!m_viewRegistry)
        return out;
    for (const QString &owner : m_viewRegistry->declaredOwners())
    {
        if (!isShellOwner(owner))
            ++out.businessOwners;
        for (const auto &c : m_viewRegistry->containersOf(owner))
            for (const auto &v : m_viewRegistry->viewsIn(c.id))
            {
                out.lines << QStringLiteral("views %1 owner=%2 container=%3 area=%4").arg(v.id, owner, c.id, c.area);
            }
        for (const auto &ce : m_viewRegistry->customEditorsOf(owner))
        {
            out.lines << QStringLiteral("customEditors %1 owner=%2 priority=%3")
                             .arg(ce.viewType, owner, QString::number(ce.priority));
        }
    }
    return out;
}

} // namespace nextpilot::plotscope::workbench
