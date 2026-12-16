#include "platform/configuration/common/configuration.h"
#include "platform/log/common/logService.h"
#include "platform/markers/common/markerService.h"
#include "workbench/services/search/common/searchService.h"
#include "workbench/services/history/browser/historyService.h"
#include "workbench/services/workingCopy/common/workingCopyBackupService.h"
#include "workbench/services/workingCopy/common/workingCopyService.h"
#include "workbench/services/workingCopy/common/workingCopyBackupTracker.h"
#include "workbench/contrib/debug/browser/debugService.h"
#include "workbench/services/editor/common/editorService.h"
#include "workbench/services/statusbar/browser/statusbar.h"
#include "workbench/services/lifecycle/common/lifecycle.h"
#include "workbench/services/themes/browser/workbenchThemeService.h"
#include "workbench/services/views/common/viewsService.h"
#include "workbench.h"
#include "workbench/browser/layout.h"
#ifdef Q_OS_LINUX
#include "workbench/browser/parts/titlebar/titlebarPart.h"
#include <QWindow>
#endif

#include "workbench/browser/parts/dialogs/dialogHandler.h"
#include "workbench/browser/parts/notifications/notificationsCenter.h"
#include "workbench/services/dialogs/common/dialogService.h"
#include "workbench/services/dialogs/browser/fileDialogService.h"
// 工作台在装配期构造 ViewsService/EditorService：accessor 取三个视图注册表需要完整类型。
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"

#include <cstdio>
#include <stdexcept>
#include <limits>

#include "workbench/services/editor/browser/editorService.h"
#include "workbench/browser/parts/statusbar/statusbarPart.h"
#include "workbench/services/views/browser/viewsService.h"
#include "workbench/contrib/quickaccess/browser/commandsQuickAccess.h"
#include "platform/quickinput/common/quickAccess.h"
#include "platform/quickinput/common/quickInput.h"  // Extensions::QuickInputService
#include "base/common/fuzzyScorer.h"                // scoreFuzzy（quickAccess provider 过滤）
#include "editor/browser/editorBrowser.h"           // ICodeEditorService / ICodeEditor（状态栏项数据源）
#include "editor/common/services/languageService.h" // ILanguageService（语言模式 picker）
#include "workbench/services/editor/browser/openWithEditorPicker.h" // OpenWithEditorPicker
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "workbench/browser/parts/editor/editorAutoSave.h"
#include "workbench/common/editor/editorInput.h"
#include "platform/commands/common/commands.h"
#include "keybindings.contribution.h"
#include "platform/keybinding/common/keybindingsRegistry.h"
#include "platform/contextkey/common/contextkey.h"
#include "platform/contextkey/browser/contextKeyService.h" // activeEditorAvailableEditorIds 键绑定
#include "base/browser/ui/actionbar/actionbar.h"

#include <DockManager.h>
#include "SARibbonBar.h"
#ifdef Q_OS_LINUX
#include "SARibbonSystemButtonBar.h"
#include "SARibbonQuickAccessBar.h"
#include "SARibbonButtonGroupWidget.h"
#include "SARibbonTitleIconWidget.h"
#include "SARibbonTabBar.h"
#endif
#include "parts/activitybar/activitybarPart.h"
#include "parts/editor/editorPart.h"
#include "parts/editor/multiEditorTabsControl.h"
#include "parts/panel/panelPart.h"
#include "parts/auxiliarybar/auxiliaryBarPart.h"
#include "parts/titlebar/titlebarPart.h"
#include "parts/sidebar/sidebarPart.h"
#include "parts/views/viewPane.h"

#include <QHBoxLayout>
#include "platform/actions/common/actions.h"
#include "platform/contextview/browser/contextView.h" // 编辑器页签右键 menuId delegate
#include "platform/theme/common/iconRegistry.h"       // 缩略图绘制器归业务 contributions，工作台只按 id 查 IconRegistry
#include "workbenchThemeService.h"

#include "workbench/services/commands/common/commandService.h"
#include "workbench/services/extensions/common/extensions.h"
#include "platform/instantiation/common/instantiationService.h"
#include "workbench/common/contributions.h"
#include "workbench/services/extensions/browser/extensionService.h"
#include "platform/theme/common/themeService.h"
#include "platform/theme/browser/iconsStyleSheet.h" // renderThemeIcon（browser 面）
#include "workbench/browser/workbench.contribution.h"
#include "workbench/browser/actions/layoutActions.h"
#include "workbench/browser/parts/panel/panelActions.h"
#include "workbench/browser/parts/auxiliarybar/auxiliaryBarActions.h"
#include "workbench/workbench.common.main.h"
#include "parts/views/viewsViewlet.h"
#include "platform/instantiation/common/extensions.h"
#include "base/common/errors.h"
#include "platform/extensions/common/extensions.h"
#include "platform/environment/common/environment.h"
#include "platform/environment/common/environmentService.h"
#include "platform/workspace/common/workspace.h"
#include "workbench/services/configuration/browser/configurationService.h"
#include "platform/storage/common/storage.h"
#include "platform/notification/common/notification.h"
#include "workbench/services/notification/common/notificationService.h"
#include "platform/configuration/common/configurationService.h"

#include "SARibbonMainWindow.h"

#include <QApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QPointer>
#include <QMimeDatabase>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QTextBlock>
#include <QAction>
#include <QCursor>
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
#include <QPushButton>
#include <QStyle>
#include <QPainter>
#include <QResource>
#include <QSaveFile>
#include <QShowEvent>
#include <QTimer>
#include <QStatusBar>
#include <QGuiApplication>
#include <QScreen>

using namespace nextpilot::plotscope::foundation;
using namespace nextpilot::plotscope::workbench;
using nextpilot::plotscope::commands::CommandPresentation;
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

// 对位基准 editorPart.ts 的 EDITOR_PART_UI_STATE_STORAGE_KEY = 'editorpart.state'，
// 存工作区存储（StorageScope.WORKSPACE）；本仓以 {editors:[...]} 对象承载页签清单。
// 置于文件前部匿名 namespace，供 saveState / restoreEditors / hasSavedState 共用。
const QString kEditorStateKey = QStringLiteral("editorpart.state");

// "#" 工作区符号 provider 单文件读取上限（防超大文件拖垮面板；与文件搜索 maxResults 同理）。
constexpr qint64 kWorkspaceSymbolMaxBytes = 512LL * 1024;

// 1 基行号 → 该行字符数（不含换行符）。对位 ITextModel.getLineMaxColumn(line) - 1，
// 供负列（从行尾倒推）解析使用；不整篇 split，避免大文件分配。
int lineLength(const QByteArray &value, int lineNumber)
{
    int current = 1;
    int length = 0;
    for (char ch : value)
    {
        if (current == lineNumber)
        {
            if (ch == '\n')
                break;
            ++length;
        }
        else if (ch == '\n')
        {
            ++current;
        }
    }
    return length;
}

// 工作台写进上下文键服务的键（VSCode 形状：由 owner 就地声明 RawContextKey，
// 不再有全局"契约键唯一表"）。键名沿点号命名空间，供 when 表达式引用。
const commands::RawContextKey<QString> kActivityActive(QStringLiteral("activity.active"), QString());
const commands::RawContextKey<QString> kEditorActive(QStringLiteral("editor.active"), QString());
const commands::RawContextKey<bool> kEditorMultiTab(QStringLiteral("editor.multiTab"), false);
const commands::RawContextKey<bool> kEditorClosable(QStringLiteral("editor.closable"), false);
// 对位 VSCode `EditorContextKeys.focus`（editorContextKeys.ts:16 editorTextFocus）与
// `EditorsVisibleContext`（workbench/common/contextkeys.ts:127 editorIsOpen）。
// find action 的 precondition（findController.ts:569/1007）= focus || editorIsOpen。
// 函数内 static（Meyers singleton）而非全局静态：QString 的构造在首次调用时发生，
// 避开加载期静态初始化——既满足 clang-tidy 的 bugprone-throwing-static-initialization，
// 也不改变 RawContextKey 契约。
const commands::RawContextKey<bool> &editorTextFocusKey()
{
    static const commands::RawContextKey<bool> k(QStringLiteral("editorTextFocus"), false);
    return k;
}
const commands::RawContextKey<bool> &editorIsOpenKey()
{
    static const commands::RawContextKey<bool> k(QStringLiteral("editorIsOpen"), false);
    return k;
}

// 对位基准 SearchService 内建的 file scheme search result provider：由工作台装配期经
// registerSearchResultProvider 登记（基准由 search workbench contribution 注册），
// 委托 SearchService 本地引擎，使 provider 表在运行时有真实消费者、fileSearch/textSearch
// 经 scheme 分派走 provider（register API 不再是测试专用死壳）。
class WorkspaceSearchResultProvider final : public ISearchResultProvider
{
public:
    ISearchComplete textSearch(const ISearchQuery &query) override
    {
        return SearchService::instance().localTextSearch(query);
    }
    ISearchComplete fileSearch(const ISearchQuery &query) override
    {
        return SearchService::instance().localFileSearch(query);
    }
};

// 逐项模糊打分并按分数降序返回命中项：对位基准各 quickAccess provider 的 `_getPicks`
// （filter 归 provider，取候选与过滤排序都在 provider 这一层完成）。空查询串原样返回。
std::vector<quickinput::IQuickPickItem> filterPickItemsByQuery(std::vector<quickinput::IQuickPickItem> items,
                                                               const QString &query)
{
    if (query.isEmpty())
        return items;
    const QString queryLower = query.toLower();
    std::vector<std::pair<int, quickinput::IQuickPickItem>> scored;
    scored.reserve(items.size());
    for (auto &item : items)
    {
        const QString haystack = QStringLiteral("%1 %2 %3").arg(item.label, item.description, item.detail);
        const int score = base::scoreFuzzy(haystack, query, queryLower, true);
        if (score > 0)
            scored.emplace_back(score, std::move(item));
    }
    std::stable_sort(scored.begin(), scored.end(),
                     [](const auto &lhs, const auto &rhs) { return lhs.first > rhs.first; });
    std::vector<quickinput::IQuickPickItem> out;
    out.reserve(scored.size());
    for (auto &entry : scored)
        out.push_back(std::move(entry.second));
    return out;
}

} // namespace

Workbench::Workbench(const product::IProductConfiguration &spec, const QString &settingsPath,
                     const QString &extensionsDir, QWidget *parent,
                     std::shared_ptr<instantiation::ServiceCollection> serviceCollection)
    : SARibbonMainWindow(parent,
                         // UseRibbonFrame    = 无边框（framelesshelper 接管拖拽/缩放/贴边，
                         //                     并由 SARibbon 自绘窗口按钮）
                         // UseRibbonMenuBar = 用 ribbon 条取代系统菜单栏
                         SARibbonMainWindowStyleFlag::UseRibbonFrame | SARibbonMainWindowStyleFlag::UseRibbonMenuBar),
      m_spec(spec), m_settingsPath(settingsPath), m_extensionsDir(extensionsDir),
      m_serviceCollection(std::move(serviceCollection))
{
    initSaribbonResources();

#ifdef Q_OS_WIN
    // Windows：切到 saribbon 内置的原生 frameless 路径，恢复拖拽贴边自动分屏（Aero Snap）。
    //
    // 根因：SARibbonMainWindow 构造时装的 SAFramelessHelper 会加 Qt::FramelessWindowHint，
    // 带该 hint 时标题栏拖拽是 helper 用 QWidget::move() 纯模拟的——系统不知道窗口在被
    // 拖动，DWM 不可能出贴边 Snap 预览/半屏/最大化分屏。
    //
    // 本仓构建宏 SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=0，saribbon 的 Windows 非 QWK
    // 原生路径（SARibbonMainWindow.cpp nativeEvent：WM_NCCALCSIZE 客户区铺满 +
    // WM_NCHITTEST 标题栏 HTCAPTION + WM_NCACTIVATE 防白边）已编译进来，只是从未启用。
    // 这里去掉 hint 并 setFrameShadowEnabled(true)（show 时自动补 WS_THICKFRAME +
    // DwmExtendFrameIntoClientArea）后：
    //   - 标题栏拖拽 → 系统 move loop → 贴边 Snap 预览/自动分屏/Aero Shake 全免费；
    //   - 标题栏双击最大化由系统处理（helper 的模拟双击收不到事件，自然退位）；
    //   - 边缘 resize 仍走 SAFramelessHelper 模拟路径（边缘是 HTCLIENT，事件可达），
    //     子件边缘转发逻辑照旧生效。
    setWindowFlags(windowFlags() & ~Qt::FramelessWindowHint);
    setFrameShadowEnabled(true);
#endif

    // 无边框窗口 1px 外沿描边：把布局整体内缩 1px，让窗口 paintEvent 画的
    // window.border 线不被 central/statusbar/menuWidget 槽盖住（QMainWindowLayout
    // 从 contentsRect 摆子件）。描边本体在 paintEvent。
    setContentsMargins(1, 1, 1, 1);

    // 窗口标题来自产品 spec；工作台内不写死任何产品名。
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
    // 先断开 qApp 上的全部订阅（receiver 是 this）：连接要到最后 ~QObject 才自然断开，
    // 而 ~QWidget 阶段 close() 会触发失活 → focusChanged——届时成员（m_parts 等）已析构，
    // lambda 读悬垂 unique_ptr 再调 updateMenus 是段错误（offscreen 实测 SIGSEGV，
    // gdb 栈：~QWidget → focusChanged → BrowserTitlebarPart::syncLayoutControls）。
    // --smoke 因 t≈0 窗口未激活掩盖了该路径，窗口活动状态下销毁必崩。
    disconnect(qApp, nullptr, this, nullptr);
    // 关窗时保存窗口状态：几何 + ADS 布局 + ribbon 页签。
    // 声明式快照，重启后可恢复；数据/扩展缺失时安全降级。
    saveState();
    // 撤掉命令接缝：注入的 lambda 捕获 this 与 m_commands（都是窗口的成员）。
    setCommandHooks(nullptr, nullptr);
    // 4/4：扩展/贡献的 dispose 可能访问 Workbench 服务，必须在宿主成员析构前完成。
    // 成员析构顺序与声明相反（platform 服务最后析构），这里显式先收扩展与贡献。
    workbenchContributionsRegistry().disposeAll();
    // 快速访问 provider 的登记句柄不随容器析构自动执行（LambdaDisposable 无析构回调），
    // 宿主卸载时显式收回：registry 是进程级单例，残留条目会让下一个工作台实例命中
    // 已析构宿主的闭包（对位基准 contribution DisposableStore 的 dispose 时机）。
    for (const auto &registration : m_quickAccessRegistrations)
        if (registration)
            registration->dispose();
    m_quickAccessRegistrations.clear();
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

    // 0) 服务容器：对位基准 `Workbench.startup()` 之前的 initServices()。容器归属见构造注释——
    //    外层 bootstrap 已建好（全局 descriptor 已登记）时这里不再重复登记；直接构造 Workbench
    //    的旧路径（单测/嵌入）仍由本类自建，行为与之前一致。
    if (!m_serviceCollection)
    {
        registerWorkbenchServices();
        m_serviceCollection = std::make_shared<instantiation::ServiceCollection>();
        for (const auto &d : instantiation::getSingletonServiceDescriptors())
            d.insert(*m_serviceCollection);
    }
    instantiation::ServiceCollection &collection = *m_serviceCollection;

    // 入口级覆盖：环境/工作区带产品与路径参数（基准由 desktop 侧 set 进 collection）。
    const QString settingsDir = m_settingsPath.isEmpty() ? QString() : QFileInfo(m_settingsPath).absolutePath();
    std::shared_ptr<const instantiation::IDescriptor> environmentDescriptor =
        std::make_shared<instantiation::SyncDescriptor<environment::IEnvironmentService>>(
            [this, settingsDir](const instantiation::ServicesAccessor &) {
                return new environment::EnvironmentService(environment::EnvironmentService::Options{
                    QCoreApplication::applicationDirPath(), settingsDir,
                    m_extensionsDir.isEmpty() ? qEnvironmentVariable("PS_EXTENSIONS_DIR") : m_extensionsDir, false});
            });
    collection.set(Extensions::EnvironmentService, environmentDescriptor);
    std::shared_ptr<const instantiation::IDescriptor> workspaceDescriptor =
        std::make_shared<instantiation::SyncDescriptor<workspace::IWorkspaceContextService>>(
            [this](const instantiation::ServicesAccessor &) {
                return new workspace::WorkspaceService(
                    m_spec.workspaceFolder.isEmpty() ? QStringList{} : QStringList{m_spec.workspaceFolder});
            });
    collection.set(Extensions::WorkspaceService, workspaceDescriptor);
    // 三个 Registry 是模块级/进程级单例（对位 MenuRegistry / Registry.as / INSTANCE），
    // 直接经访问器取用，不进 serviceCollection（见下方取用指针段）。
    // Workbench 自身实现 IWorkbenchLayoutService（对位 VSCode workbench.ts 把
    // WorkbenchLayout set 进 serviceCollection）；Action2 的 run(accessor) 经它访问各 Part 显隐。
    collection.set(Extensions::LayoutService, static_cast<IWorkbenchLayoutService *>(this));

    m_rootServices = std::make_unique<instantiation::InstantiationService>(m_serviceCollection);

    // 取用指针：实例归容器，Workbench 只借。
    const auto accessor = m_rootServices->accessor();
    m_services = m_rootServices.get();
    m_configuration = accessor.get(Extensions::ConfigurationService);
    m_statusbar = accessor.get(Extensions::StatusbarSpecs);
    // 接口读回面（对位 VSCode `IStatusbarService`）：同一实例再登记一份，容器不拥有、不析构。
    // 必须在下方 Starting contribution（:261）实例化之前就位——editor contribution 经
    // `Extensions::StatusbarService` 取接口声明状态栏项，不能再摸外壳实现类型 StatusbarService。
    m_serviceCollection->set(Extensions::StatusbarService, static_cast<IStatusbarService *>(m_statusbar));
    m_log = accessor.get(Extensions::LogService);
    m_outputService = accessor.get(Extensions::OutputService);
    m_theme = accessor.get(Extensions::ThemeManager);
    // 接口读回面（VSCode `themeService`）：同一实例再登记一份，容器不拥有、不析构。
    m_serviceCollection->set(Extensions::ThemeService, static_cast<IThemeService *>(m_theme));
    m_environmentService = accessor.get(Extensions::EnvironmentService);
    m_storageService = accessor.get(Extensions::StorageService);
    m_workspaceService = accessor.get(Extensions::WorkspaceService);
    m_notificationService = accessor.get(Extensions::NotificationService);
    m_dialogService = accessor.get(Extensions::DialogService);
    m_fileDialogService = accessor.get(Extensions::FileDialogService);
    // 关闭生命周期：取服务并订阅 onWillShutdown → saveState（对位基准
    // onWillShutdown 里 flush storage/settings）。closeEvent 统一经 shutdown() 触发。
    m_lifecycleService = accessor.get(instantiation::kLifecycleService);
    if (m_lifecycleService && m_lifecycleService->onWillShutdown())
    {
        m_lifecycleSubscription = m_lifecycleService->onWillShutdown()([this] { saveState(); });
    }

    // 对位基准 WorkingCopyBackupService 构造注入 userRoamingDataHome + workspace.id：
    // 备份目录 <userDataDir>/User/Backups/<workspaceId>（workspace.id 与 storage 同用 empty-window）。
    // 目录解析以回调注入，避免备份服务反向依赖 environment/workspace 层（C++ 承载差异）。
    {
        const QString userDataDir = m_environmentService ? m_environmentService->userDataDir() : QString();
        WorkingCopyBackupService::instance().setBackupHomeProvider([userDataDir]() {
            if (userDataDir.isEmpty())
                return QString();
            return userDataDir + QStringLiteral("/User/Backups/") +
                   QString::fromLatin1(storage::EMPTY_WINDOW_WORKSPACE_ID);
        });
    }
    // 注入真实模态对话框渲染器（VSCode browser 层对话框展示对位）：GUI 有 Widgets，
    // 订阅 DialogService.onWillShowDialog，把 model 的对话框弹成 QMessageBox/QInputDialog。
    if (auto *concreteDialogService = dynamic_cast<dialogs::DialogService *>(m_dialogService))
        m_dialogHandler = std::make_unique<BrowserDialogHandler>(concreteDialogService, this);

    // 注入文件对话框原生渲染器：契约与 Qt 弹窗解耦，QPointer 捕获宿主窗口避免悬垂。
    if (auto *fileDialogs = dynamic_cast<dialogs::FileDialogService *>(m_fileDialogService))
    {
        const QPointer<QWidget> host = this;
        // Qt filter 串："名称 (*.ext1 *.ext2);;名称2 (*.ext3)"。
        const auto qtFilterString = [](const std::optional<QList<dialogs::FileFilter>> &filters) {
            QStringList out;
            if (!filters)
                return QString();
            for (const auto &f : *filters)
            {
                QStringList patterns;
                for (const auto &ext : f.extensions)
                    patterns << (ext.startsWith(QStringLiteral("*")) ? ext : QStringLiteral("*") + ext);
                out << (f.name + QStringLiteral(" (") + patterns.join(QLatin1Char(' ')) + QStringLiteral(")"));
            }
            return out.join(QStringLiteral(";;"));
        };
        const auto uriPath = [](const std::optional<foundation::URI> &uri) { return uri ? uri->path() : QString(); };

        fileDialogs->setOpenHandler(
            [host, qtFilterString, uriPath](const dialogs::IOpenDialogOptions &options) -> QList<foundation::URI> {
                const QString title = options.title.value_or(options.canSelectFolders && !options.canSelectFiles
                                                                 ? QStringLiteral("选择文件夹")
                                                                 : QStringLiteral("选择文件"));
                const QString startPath = uriPath(options.defaultUri);
                const QString filter = qtFilterString(options.filters);
                QList<foundation::URI> result;

                if (options.canSelectFolders && !options.canSelectFiles)
                {
                    const QString dir = QFileDialog::getExistingDirectory(host.data(), title, startPath);
                    if (!dir.isEmpty())
                        result << foundation::URI::file(dir);
                }
                else if (options.canSelectMany)
                {
                    for (const auto &file : QFileDialog::getOpenFileNames(host.data(), title, startPath, filter))
                        result << foundation::URI::file(file);
                }
                else
                {
                    const QString file = QFileDialog::getOpenFileName(host.data(), title, startPath, filter);
                    if (!file.isEmpty())
                        result << foundation::URI::file(file);
                }
                return result;
            });

        fileDialogs->setSaveHandler([host, qtFilterString, uriPath](
                                        const dialogs::ISaveDialogOptions &options) -> std::optional<foundation::URI> {
            const QString file =
                QFileDialog::getSaveFileName(host.data(), options.title.value_or(QStringLiteral("保存文件")),
                                             uriPath(options.defaultUri), qtFilterString(options.filters));
            if (file.isEmpty())
                return std::nullopt;
            return foundation::URI::file(file);
        });

        fileDialogs->setSaveConfirmHandler(
            [host](const QList<std::variant<QString, foundation::URI>> &names) -> dialogs::ConfirmResult {
                QStringList lines;
                for (const auto &n : names)
                {
                    if (std::holds_alternative<QString>(n))
                        lines << std::get<QString>(n);
                    else
                        lines << std::get<foundation::URI>(n).path();
                }
                QMessageBox box(host.data());
                box.setIcon(QMessageBox::Question);
                box.setWindowTitle(QStringLiteral("保存更改"));
                box.setText(QStringLiteral("以下文件有未保存的更改：\n%1").arg(lines.join(QLatin1Char('\n'))));
                QPushButton *save = box.addButton(QStringLiteral("保存"), QMessageBox::AcceptRole);
                box.addButton(QStringLiteral("不保存"), QMessageBox::DestructiveRole);
                box.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
                box.exec();
                QAbstractButton *clicked = box.clickedButton();
                if (clicked == save)
                    return dialogs::ConfirmResult::SAVE;
                // 取消按钮（RejectRole）→ CANCEL；不保存 → DONT_SAVE。
                return clicked && box.buttonRole(clicked) == QMessageBox::RejectRole
                           ? dialogs::ConfirmResult::CANCEL
                           : dialogs::ConfirmResult::DONT_SAVE;
            });

        // Ctrl+O 文件对话框选中后的落地：对位基准 FileDialogService.setOpenFilesHandler
        // （vs/workbench/services/dialogs/browser/fileDialogService.ts），把 pick 到的 URI
        // 经 IEditorService 打开。
        // 延迟执行（用户交互期），此时 m_editorService 已就绪。
        fileDialogs->setOpenFilesHandler([this](const QList<foundation::URI> &picked) {
            for (const foundation::URI &uri : picked)
                openEditorForPath(uri.path());
        });
    }
    // 命令服务先取：容器按创建逆序 dispose，扩展析构会 dispose 自己注册命令的 IDisposable
    // （HelloExtension::dispose -> m_commandRegistration->dispose()），必须早于命令服务销毁。
    m_commandService = dynamic_cast<commands::CommandService *>(accessor.get(Extensions::CommandService));
    m_extensionService = accessor.get(Extensions::ExtensionService);
    // 三个 Registry 走模块级/进程级单例访问器（对位 VSCode export const / Registry.as / INSTANCE），
    // 不经容器；成员持指针只为局部复用，指针所有权归函数内 static。
    m_menuRegistry = &workbench::menuRegistry();
    m_viewsRegistry = &workbench::viewsRegistry();
    m_viewProviderService = accessor.get(Extensions::ViewProviderService);
    m_editorResolver = accessor.get(Extensions::EditorResolverService);
    // OpenWithEditorPicker（对位基准）注入 QuickInput + Resolver。
    if (auto *quickInput = accessor.get(quickinput::Extensions::QuickInputService); quickInput && m_editorResolver)
        m_openWithPicker = std::make_unique<OpenWithEditorPicker>(quickInput, m_editorResolver);
    // 关联设置（workbench.editorAssociations）的读写落点：解析器只认接口，
    // 物理存储是设置配置服务（Extensions::ConfigSpecs，对位 IConfigurationService）。
    if (m_editorResolver)
        if (auto *settingsConfiguration = accessor.get(Extensions::ConfigSpecs))
            m_editorResolver->setConfigurationService(
                static_cast<workbench::IConfigurationService *>(settingsConfiguration));
    m_contributionRegistry = &workbench::workbenchContributionsRegistry();
    m_configurationSpecs = accessor.get(Extensions::ConfigSpecs);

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
    // 键位表先于 Action2 注册就位：registerAction2 在其内注册键位规则
    // （对位基准 registerKeybindingRule，键位由 descriptor 驱动而非硬编码表）。
    if (!m_keybindings)
        m_keybindings = std::make_unique<KeybindingsRegistry>();
    // 布局动作按 VSCode 基准文件组织，走 Action2 descriptor 声明。
    registerLayoutActions(commands::commandsRegistry(), *m_menuRegistry, *m_keybindings);
    registerPanelActions(commands::commandsRegistry(), *m_menuRegistry, *m_keybindings);
    registerAuxiliaryBarActions(commands::commandsRegistry(), *m_menuRegistry, *m_keybindings);

    // 5) build（renderWorkbench）：骨架 + 部件 + 命令层。
    build(m_rootServices.get(), *m_commandService, m_extensionService, *m_menuRegistry);

    // 6) 其余生命周期阶段。
    // Ready 阶段的贡献（如 dataset 的视图/加载贡献）依赖 build() 内才入 collection 的
    // EditorService，且会向 viewsRegistry 追加容器/视图声明。实例化后统一重建一次 UI，
    // 让这些声明被 activitybar/ribbon 消费（对位基准 lifecycle.phase=Ready 触发的刷新）。
    // rebuild/refresh/declareViewToggleCommands 均幂等（见 build 尾部同组调用）。
    m_contributionRegistry->instantiate(*m_rootServices, LifecyclePhase::Ready);
    if (m_viewsService)
        declareViewToggleCommands();
    if (m_parts.ribbon)
        m_parts.ribbon->refresh();
    if (m_parts.activitybar)
        m_parts.activitybar->rebuild();
    m_contributionRegistry->instantiate(*m_rootServices, LifecyclePhase::Restored);
    m_contributionRegistry->instantiate(*m_rootServices, LifecyclePhase::Eventually);
}

bool Workbench::registerExtension(
    const IExtensionDescription &description,
    std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)> factory)
{
    IExtensionDescription external = description;
    external.isBuiltin = false;
    return queueOrRegister(std::move(external), std::move(factory), false);
}

bool Workbench::registerBuiltinExtension(
    const IExtensionDescription &description,
    std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)> factory)
{
    IExtensionDescription builtin = description;
    builtin.isBuiltin = true;
    return queueOrRegister(std::move(builtin), std::move(factory), true);
}

bool Workbench::queueOrRegister(
    IExtensionDescription description,
    std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)> factory,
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
                a.slotId = QStringLiteral("ribbon.group.view.views");
                a.icon = view.icon;
                a.order = order++;
                // 命令面：id 是工作台自己的命名空间，handler 归工作台（runShellAction）。
                // 此处早于 buildCommandLayer，直接借 CommandService 的注册表，避免元数据丢失。
                if (!m_commandService)
                    continue;
                auto &commandRegistry = m_commandService->registry();
                CommandPresentation toggle;
                toggle.id = a.id;
                toggle.title = a.label;
                toggle.category = QStringLiteral("视图");
                toggle.icon = a.icon;
                toggle.provider = QStringLiteral("app.shell");
                (void)commandRegistry.addCommandPresentation(toggle);
                const QString toggleId = a.id;
                commandRegistry.registerCommand(toggleId, [this, toggleId](const QVariantMap &) {
                    QString error;
                    if (!runShellAction(toggleId, &error))
                        throw std::runtime_error(error.isEmpty() ? "shell command failed" : error.toStdString());
                    return QVariant(true);
                });

                // 元数据就位后再挂菜单项，避免 menuChanged 触发的首次 rebuild 读到无元数据项。
                const QString pageId = groupPage.value(a.slotId);
                if (!pageId.isEmpty())
                    (void)m_menuRegistry->appendMenuItem(
                        nextpilot::plotscope::workbench::MenuId::menubar(pageId),
                        nextpilot::plotscope::workbench::RibbonMenuItem{a.id, a.slotId, QString(), QVariant(), a.order,
                                                                        QStringLiteral("core.workbench")});
                // 对位基准：动态命令显式贡献到 MenuId.CommandPalette，供命令面板按贡献点收集。
                (void)m_menuRegistry->appendMenuItem(
                    nextpilot::plotscope::workbench::MenuId::commandPalette(),
                    nextpilot::plotscope::workbench::RibbonMenuItem{a.id, QString(), QString(), QVariant(), 0,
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

    // 装载 search / debug / history 服务（对位基准 workbench.common.main.ts registerSingleton）。
    // 三者为进程级单例：工作台装配期触碰一次完成装载，lua 编辑器后续经 instance() 取用。
    (void)SearchService::instance();
    (void)DebugService::instance();
    // 对位基准 HistoryService 构造注入 IEditorService / workspace context：
    // 注入点在 m_editorService 就位后（见下方 560 行附近的 set 段），此处先触碰单例完成装载。
    (void)HistoryService::instance();

    // 工作台读回服务：Ribbon 页组/视图声明
    // 经 workbench 接口；实现由装配层注册进服务容器。扩展主题 token 走 VSCode 原生
    // WorkbenchThemeService::registerExtensionTokens/Colors，不经工作台读回服务。
    // 尚未装配（build 前/冒烟极简装配）时保持 nullptr，各读回点退化为空。
    using namespace nextpilot::plotscope::instantiation;
    using namespace nextpilot::plotscope::workbench;

    // 工作台部件：VSCode Workbench 结构——Layout 持 ADS，各 Part 持自己区域的状态。
    m_layout = std::make_unique<Layout>();
    // 文件图标 languageIds 兜底层（对位 getIconClasses 的 languageService）：注入到 Layout，
    // 供页签/视图图标在文件名/扩展名未命中时经 ILanguageService 推断 languageId 取图标。
    if (m_services)
        m_layout->setLanguageService(m_services->accessor().get(Extensions::LanguageService));
    // 数据格式图标兜底层（contributes.datatypes，仓内扩展点）：`.ulg`/`.mdf4` 等数据格式
    // 不是语言，不进 ILanguageService；声明携带 icon 时在级联第 4 层生效。
    if (m_extensionService)
        m_layout->setDatatypes(&m_extensionService->datatypesRegistry());
    m_parts.ribbon = std::make_unique<BrowserTitlebarPart>();
    m_parts.activitybar = std::make_unique<ActivitybarPart>();
    m_parts.sidebar = std::make_unique<SidebarPart>();
    m_parts.panel = std::make_unique<PanelPart>();
    m_parts.auxiliaryBar = std::make_unique<AuxiliaryBarPart>();
    m_parts.editor = std::make_unique<EditorPart>();
    // 编辑器页签条右侧的 ＋（owner 要求的自建增强，方便新建；基准默认无此按钮）：
    // 壳只画按钮，开新文档的命令由贡献实现，组合根把点击翻译成
    // workbench.action.files.newUntitledFile。
    m_parts.editor->setNewEditorHandler(
        [this]() { (void)executeCommand(QStringLiteral("workbench.action.files.newUntitledFile")); });
    // 编辑器标签栏右侧"拆分编辑器"按钮（对位 VSCode Split Editor）：走同一条命令路径。
    m_parts.editor->setSplitEditorHandler(
        [this]() { (void)executeCommand(QStringLiteral("workbench.action.splitEditor")); });
    // 面包屑控制条的服务注入：对位基准由 DI 给 BreadcrumbsControlFactory 提供配置与主题，
    // 控制条自己取数、自己呈现；编辑器不参与这条链路。
    m_parts.editor->setBreadcrumbServices(
        m_configurationSpecs, static_cast<IThemeService *>(m_theme), &m_outlineModelService,
        m_services ? m_services->accessor().get(quickinput::Extensions::QuickInputService) : nullptr);
    // 编辑器菜单公共通道：Part 无 DI 访问器，由组合根经 DI 取 IContextMenuService 弹菜单。
    // 对位基准 workbench/common/contextkeys.ts:92 的 activeEditorAvailableEditorIds 键。
    // menuId 决定弹哪个菜单：editor/title/context（页签右键）与 editor/title（"..."）
    // 是基准里两个不同的 MenuId，各自动作集不同。tabIndex >= 0 时先激活被点页签。
    auto showEditorMenu = [this](const QPoint &screenPos, const QString &menuId, int tabIndex) {
        auto *ctxMenuSvc = m_services ? m_services->accessor().get(Extensions::ContextMenuService) : nullptr;
        if (!ctxMenuSvc)
            return;
        if (tabIndex >= 0)
            m_parts.editor->activateIndex(tabIndex);
        auto &ctx = commands::contextKeyService();
        ctx.set(commands::ContextKeyScope::View, QStringLiteral("activeEditorAvailableEditorIds"), true);
        // 菜单项 precondition 上下文（对位基准 contextkeys.ts）：
        // editorGroupEditorsCount = 激活组编辑器数（组模型 count，不含不可关闭占位），
        // activeEditorLastInGroup = 当前页签是否组内最后一个。供 Close Others /
        // Close to the Right 的 when 求值，避免把不适用的项显示成死键。
        workbench::EditorGroupModel *model = m_parts.editor->activeGroupModel();
        ctx.set(commands::ContextKeyScope::View, QStringLiteral("editorGroupEditorsCount"), model ? model->count() : 0);
        const int tabCount = m_parts.editor->widgets().size();
        const int current = m_parts.editor->currentIndex();
        ctx.set(commands::ContextKeyScope::View, QStringLiteral("activeEditorLastInGroup"),
                current >= 0 && current >= tabCount - 1);
        struct EditorMenuDelegate final : IContextMenuMenuDelegate
        {
            QPoint screenPos;
            QString menu;
            QRect getAnchor() const override { return QRect(screenPos, QSize(1, 1)); }
            QString menuId() const override { return menu; }
        } delegate;
        delegate.screenPos = screenPos;
        delegate.menu = menuId;
        ctxMenuSvc->showContextMenu(delegate);
    };
    // 页签右键 → editor/title/context（EditorTitleContext）。
    m_parts.editor->setContextMenuHandler([showEditorMenu](const QPoint &screenPos, int tabIndex) {
        showEditorMenu(screenPos, MenuId::editorTitleContext(), tabIndex);
    });
    // 标题栏"..." → editor/title（EditorTitle 动作菜单，U2）。
    m_parts.editor->setEditorTitleMenuHandler(
        [showEditorMenu](const QPoint &screenPos) { showEditorMenu(screenPos, MenuId::editorTitle(), -1); });
    // 页签双击（对位基准 multiEditorTabsControl.ts:1261）：未固定页 → pin（预览转永久）；
    // 已固定页 → 按 workbench.editor.doubleClickTabToToggleEditorGroupSizes 切组尺寸。
    // 决策逻辑在 parts/editor/multiEditorTabsControl.h（对位基准 multiEditorTabsControl.ts:1261，可单测）。
    m_parts.editor->setTabDoubleClickHandler([this](int tabIndex) {
        workbench::EditorInputPtr input = m_parts.editor->inputAt(tabIndex);
        const bool hasEditor = static_cast<bool>(input);
        workbench::EditorGroupModel *model = m_parts.editor->activeGroupModel();
        const bool pinned = hasEditor && model && model->isPinned(input);
        const QString mode =
            m_configurationSpecs
                ? m_configurationSpecs
                      ->getValue(QStringLiteral("workbench.editor.doubleClickTabToToggleEditorGroupSizes"))
                      .toString(workbench::MultiEditorTabsControl::defaultDoubleClickTabMode())
                : workbench::MultiEditorTabsControl::defaultDoubleClickTabMode();
        switch (workbench::MultiEditorTabsControl::onTabDoubleClick(hasEditor, pinned, mode))
        {
            case workbench::MultiEditorTabsControl::DoubleClickTabAction::Pin:
                if (model && input)
                    (void)model->pin(input); // 真实状态变更：预览态 → 固定（fire EditorPin）
                break;
            case workbench::MultiEditorTabsControl::DoubleClickTabAction::ToggleGroup:
            case workbench::MultiEditorTabsControl::DoubleClickTabAction::None:
            default:
                // 形态差异如实登记：ADS 无 VSCode editor group 的 maximize/expand 尺寸概念，
                // 本仓只有 splitEditor 的组分裂，无组宽度/最大化切换能力，故 ToggleGroup 无对位动作；
                // None 为 off/无 editor 的基准无动作。二者都不造假命令、不画死键；配置与决策保留
                // 以对位基准 schema 与分支语义（纯逻辑层 MultiEditorTabsControl::onTabDoubleClick 可测三分支）。
                break;
        }
    });
    m_parts.statusbar = std::make_unique<StatusbarPart>();
    m_parts.viewPane = std::make_unique<ViewPane>();

    // 读回服务由用它的 Part 借用持有：Activity 声明归 ActivitybarPart，Ribbon 页归 BrowserTitlebarPart。
    m_parts.ribbon->setMenuRegistry(m_menuRegistry);
    m_parts.ribbon->setCommandsRegistry(&m_commandService->registry());
    // 标题栏 Layout Controls 的按下态读真实区域显隐（对位 VSCode
    // LayoutControlMenu 的 toggled 条件 SideBarVisibleContext / PanelVisibleContext /
    // AuxiliaryBarVisibleContext）。Part 尚未建好时 isVisible 返回 false，安全。
    m_parts.ribbon->setLayoutVisibilityProvider([this](const QString &part) {
        if (part == QLatin1String("Sidebar"))
            return isVisible(Parts::Sidebar);
        if (part == QLatin1String("Panel"))
            return isVisible(Parts::Panel);
        if (part == QLatin1String("AuxiliaryBar"))
            return isVisible(Parts::AuxiliaryBar);
        return false;
    });
    m_parts.viewPane->setMenuRegistry(m_menuRegistry);
    // 部件间协作：Activity 需要停靠表（Layout）、左栏成员表（SidebarPart）与页签（BrowserTitlebarPart）。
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
    // 辅助栏 Part 独立持有显隐契约（对位 VSCode AuxiliaryBarPart），停靠仍走 Layout。
    m_parts.auxiliaryBar->attach([this](nextpilot::plotscope::workbench::ViewContainerLocation location) {
        return m_layout->panels().value(location, nullptr);
    });
    // 状态栏由 QMainWindow 懒建；读数与写入面归 StatusbarPart。
    m_parts.statusbar->attach(statusBar());
    for (Part *part : {static_cast<Part *>(m_parts.ribbon.get()), static_cast<Part *>(m_parts.activitybar.get()),
                       static_cast<Part *>(m_parts.sidebar.get()), static_cast<Part *>(m_parts.panel.get()),
                       static_cast<Part *>(m_parts.auxiliaryBar.get()), static_cast<Part *>(m_parts.editor.get()),
                       static_cast<Part *>(m_parts.statusbar.get())})
        m_layout->registerPart(part);
    // ADS 建好后的通栏拼装（ActivityBarCompositeBar | dock 容器）归 Workbench（本窗口）。
    m_layout->setDockCreatedHandler([this]() { ensureActivityShell(); });
    // 视图标题栏动作由 ViewPane 读 MenuRegistry 的 view/title 条目（Layout 摆页签时取用）。
    m_layout->setTitleActionsProvider(
        [this](QWidget *dock, const QString &pageKey) { return m_parts.viewPane->titleActions(dock, pageKey); });
    // 动作侧订阅既有 MenuRegistry 变更信号：菜单项变化时 Ribbon 部件自重建。
    if (m_menuRegistry)
        QObject::connect(m_menuRegistry, &workbench::MenuRegistry::menuChanged, this,
                         [this]() { m_parts.ribbon->refresh(); });

    // 通知中心（对位 VSCode NotificationsCenter）：订阅 NotificationService.model，
    // 渲染 toast + 中心列表 + 进度 + 行为按钮。
    if (auto *notifyService = dynamic_cast<notification::NotificationService *>(m_notificationService))
    {
        m_notificationsCenter =
            std::make_unique<NotificationsCenter>(&notifyService->model(), this, notifyService, [this]() {
                (void)m_commandService->executeCommand(QStringLiteral("workbench.action.openSettings"), {});
            });
        // toast 投影仍保留（对位 notificationsStatus.ts）：每条通知同时在状态栏闪一条，
        // Error/Warning 带级别前缀；完整历史与操作在通知中心浮层。
        QObject::connect(notifyService, &notification::NotificationService::didNotify, this,
                         [this](const notification::INotification &n) {
                             QString prefix;
                             if (n.severity == notification::Severity::Error)
                                 prefix = QStringLiteral("[错误] ");
                             else if (n.severity == notification::Severity::Warning)
                                 prefix = QStringLiteral("[警告] ");
                             m_parts.statusbar->showMessage(prefix + n.message);
                         });
    }

    // files.autoSave 控制器（对位 files.contribution.ts 的 auto save 行为，F13）。
    // 全部经回调注入：配置读 files.autoSave / files.autoSaveDelay，状态读活动编辑器，
    // 保存走 saveDirtyEditorForAutoSave，焦点归属问 EditorPart（不反向依赖具体 part 类型）。
    m_autoSave = std::make_unique<EditorAutoSave>(
        [this]() -> QString {
            return m_configurationSpecs ? m_configurationSpecs->getValue(QStringLiteral("files.autoSave")).toString()
                                        : QString();
        },
        [this]() -> int {
            return m_configurationSpecs ? m_configurationSpecs->getValue(QStringLiteral("files.autoSaveDelay")).toInt()
                                        : EditorAutoSave::kDefaultDelayMs;
        },
        [this]() -> EditorAutoSave::State {
            EditorAutoSave::State s;
            if (!m_parts.editor)
                return s;
            EditorGroupModel *model = m_parts.editor->groupModel(m_parts.editor->activeGroupIndex());
            const EditorInputPtr input = model ? model->activeEditor() : EditorInputPtr();
            s.hasEditor = input != nullptr;
            s.dirty = input && input->isDirty();
            ICodeEditor *editor = m_parts.editor->getActiveCodeEditor();
            if (editor && editor->hasModel())
                s.content = editor->modelValue();
            return s;
        },
        [this]() -> bool { return saveDirtyEditorForAutoSave(); },
        [this](QObject *focus) -> bool {
            return m_parts.editor && focus && m_parts.editor->containsFocus(qobject_cast<QWidget *>(focus));
        },
        this);

    // 状态栏写入面归 StatusbarPart（`IStatusbarService` 工作台内实现）。
    m_parts.statusbar->showMessage(QStringLiteral("就绪"));
    // Ribbon 上下文页签：部件不认识命令库，求值器由外壳注入。
    // 用当前上下文快照求值；上下文一改，updateCommandContext 会触发重算。
    m_parts.ribbon->setWhenEvaluator([this](const QString &when) {
        if (!m_commands)
            return true;
        return commands::contextKeyService().whenExpr(when).evaluate(commands::contextKeyService());
    });
    // 视图标题栏动作由 ViewPane 直接读 MenuRegistry 的 view/title 条目；
    // when 作用域注入 `view`=当前 viewId，标题/图标/执行路径归命令层。
    // 工作台内三个工作台服务：读回/创建/摆放合成一份，注册进容器供模块按名取用。
    if (services)
    {
        auto *declarations = &workbench::viewsRegistry();
        auto *providers = services->accessor().get(Extensions::ViewProviderService);
        auto *resolver = services->accessor().get(Extensions::EditorResolverService);
        if (declarations && providers && resolver)
        {
            m_views = new ViewsService(*declarations, *providers, *this, m_commandService, m_layout.get(),
                                       m_parts.editor.get(), m_parts.sidebar.get(), m_parts.activitybar.get(), this);
            m_views->setWhenEvaluator([this](const QString &when) {
                if (!m_commands || when.isEmpty())
                    return true;
                return commands::contextKeyService().whenExpr(when).evaluate(commands::contextKeyService());
            });
            m_editor = new EditorService(*resolver, m_layout.get(), m_parts.editor.get(), this, m_notificationService,
                                         m_storageService);
            m_viewsService = m_views;
            m_editorService = m_editor;
            // Activity 声明读回面要在 rebuild 之前就位（containersIn("activitybar")）。
            m_parts.activitybar->setViewsService(m_views);
            // 读回面登记：对位基准 `serviceCollection.set(id, instance)`。
            m_serviceCollection->set(Extensions::ViewsService, static_cast<IViewsService *>(m_views));
            m_serviceCollection->set(Extensions::EditorService, static_cast<IEditorService *>(m_editor));
            // 对位基准 HistoryService 构造注入 IEditorService + workspace context。
            HistoryService::instance().setEditorService(m_editor);
            HistoryService::instance().setWorkspaceFolderProvider([this]() { return workspaceFolder(); });
            // 对位基准 getStack 取 activeGroup：groupKey = 当前激活编辑器组索引。
            HistoryService::instance().setScopeKeyProvider([this]() {
                EditorPart *part = editorPart();
                return part ? QString::number(part->activeGroupIndex()) : QString();
            });
            // 对位基准 WorkingCopyBackupTracker 构造注入 IWorkingCopyService + IEditorService：
            // tracker 订阅脏态/内容变化落备份，恢复时打开编辑器并 resolve 回填。
            WorkingCopyBackupTracker::instance().setWorkingCopyService(&WorkingCopyService::instance());
            WorkingCopyBackupTracker::instance().setEditorService(m_editor);
            // 对位 VSCode `collection.set(IDebugService/ICodeEditorService, instance)`。
            // DebugService 为进程单例；EditorPart 承载 ICodeEditorService（取聚焦/激活编辑器）。
            m_serviceCollection->set(Extensions::DebugService, static_cast<IDebugService *>(&DebugService::instance()));
            m_serviceCollection->set(Extensions::CodeEditorService,
                                     static_cast<ICodeEditorService *>(m_parts.editor.get()));
            // IStatusbarService 接口读回面已在 startup() 早期（:231）就位，供 Starting contribution 取用。
            // 声明读回面在激活前就位：rebuild / declareViewToggleCommands 依赖它。
            setPanelReferenceContext(m_spec.defaultPanels, m_viewsService, m_editorService);
        }
    }
    // 状态栏：先接好信号，模块 onAttach（activate 内）声明状态项时即可排布。
    setupStatusBar();

    m_parts.activitybar->setActivatedHandler([this](const ActivityItem &spec) {
        // Activity 的侧栏切换由 ActivitybarPart 完成；这里只处理"要打开哪个中央面板"。
        // 中央编辑器引用不在 ActivityItem 里：按容器 id 从 ActivitybarPart 读回
        // IViewContainer（装配期绑定），工作台只透传不解析 uri；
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
    //    SARibbon/ADS 选择器归 BrowserTitlebarPart/Layout，它们订阅后各自套用——守
    //    "绑定器是唯一知道 SARibbon/ADS 的地方"。
    if (services)
        m_serviceCollection->set(Extensions::ThemeService, static_cast<IThemeService *>(m_theme));
    QObject::connect(m_theme, &WorkbenchThemeService::themeChanged, this, [this](WorkbenchThemeService::Theme) {
        m_parts.ribbon->applyTheme(*m_theme);
        // 图标是按当时主题的 `foreground` 烘焙成位图的（Qt 侧特例，见 themeIconRenderer），
        // 只换 QSS/palette 不会重着色，必须重建一次动作才能拿到新色。
        // rebuild() 与装配尾部同一条幂等入口，先铲旧 category 再重建，不会累积。
        m_parts.ribbon->refresh();
        m_layout->applyDockTheme(*m_theme);
        // 空组水印同一个道理：条目图标按主题 foreground 烘焙成位图，字标是两套资源
        // （letterpress-light/dark）。只换 QSS 不会重着色，必须按新主题重灌一次。
        applyEditorWatermark();
        // 语义色的消费由画布自己完成：AxesView 订阅 palette change 后
        // 从 WorkbenchThemeService 取实色重推；换肤经 themeChanged/palette 传播，
        // 工作台不再持有跨画布色表，也不经任何"token 读回服务"重推。
    });
    m_theme->applyCurrent(); // 把 settings 里的初始值落到全局 QSS 与 ribbon
    // 主题命令沿用基准 id（themes.contribution.ts:405 / :786）：selectTheme 按名选主题，
    // toggleLightDarkThemes 在明暗之间切换。读当前主题走 service，不设命令。
    commands::commandsRegistry().registerCommand(
        QStringLiteral("workbench.action.selectTheme"), [this](const QVariantMap &args) {
            const QString name = args.value(QStringLiteral("theme"), QStringLiteral("light")).toString();
            m_theme->setTheme(name == QStringLiteral("dark") ? theme::ColorScheme::DARK : theme::ColorScheme::LIGHT);
            return QVariant(m_theme->currentName());
        });
    commands::commandsRegistry().registerCommand(QStringLiteral("workbench.action.toggleLightDarkThemes"),
                                                 [this](const QVariantMap &) {
                                                     m_theme->toggle();
                                                     return QVariant(m_theme->currentName());
                                                 });

    // 2.2) 「文件 → 设置」= 工作台内置 Settings editor 页签（非模态对话框）。
    //   直接走基准命令 workbench.action.openSettings（由 PreferencesActionsContribution 注册真实 handler），
    //   不再保留本仓自造的 preferences.open 中转别名。

    // 3) 装模块（GUI 模式：会调用 onAttach，模块可自带界面入口）
    if (m_extensionService)
        m_extensionService->activateByEvent(QStringLiteral("onStartupFinished"), QStringList());

    // 扩展 contributes 由装配层在 activate 时灌入，工作台只读。
    // 灌回后由工作台重建一次 ribbon 与 ActivityBarCompositeBar——原声明灌回尾部的
    // rebuild 调用随之搬家，工作台在装配完成点统一重建（幂等）。
    declareViewToggleCommands(); // 视图页开关动作：按已声明视图动态注册（无业务字面量）
    m_parts.ribbon->refresh();
    m_parts.activitybar->rebuild();

    // 3.0-) 模块 onAttach 声明的扩展色/token 已在 extensionService 激活时经
    // WorkbenchThemeService::registerExtensionTokens/Colors 灌入（VSCode contributes 路径）。

    // 3.0) 默认面板布局：清单来自产品 spec（完整产品 / 空工作台各一份）。
    // 业务面板全部由 views 声明（owner data/plot/script/automotive），工作台
    // 内置面板同口径——defaultPanels 全走 openView，落区由
    // viewsContainers[].area 决定，placement 不带落区字段。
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
            QString error;
            const QVariant result = m_commands->executeById(actionId, args, &error);
            if (!result.isValid())
                m_parts.statusbar->showMessage(QStringLiteral("动作失败: %1").arg(error));
            // 命令可能改了文档/视图状态，按钮态当场重算（对位基准菜单项 checked/enabled 求值）。
            updateCommandContext();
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
        (void)m_commandService->executeCommand(commandId, params);
    };
    m_dispatch = dispatcher;
    m_parts.ribbon->setCommandDispatcher(dispatcher);

    // 4) ribbon 重建：把工具箱的 UI 贡献 + 模块的本地入口一起渲染出来
    m_parts.ribbon->refresh();

    // 4b) 聚焦变化即重算按钮态：画布拖框缩放/平移只改视图状态、不跑命令，
    //     勾选态与可用态（如"撤销视图"）必须跟着焦点变化刷新，否则按钮停在旧值上像死键。
    QObject::connect(qApp, &QApplication::focusChanged, this, [this]() {
        if (m_parts.ribbon)
            m_parts.ribbon->updateMenus();
    });

    // 5) 命令层：统一命令、命令面板与键位（依赖 ribbon 动作已建好）
    buildCommandLayer();
    // 命令注册表注入视图标题栏部件：标题/图标/执行路径走命令层。
    m_parts.viewPane->setCommandsRegistry(m_commands);

    // 6) 恢复上次的窗口状态（首次运行则安全跳过）
    restoreState();
}

void Workbench::closeEvent(QCloseEvent *event)
{
    // 对位基准 WorkingCopyBackupTracker.onWillShutdown → joinBackups()：
    // 常规落备份已由 tracker 订阅 WorkingCopyService 脏态信号驱动；这里先冲刷所有 pending，
    // 确保退出前写盘完成。再遍历脏编辑器兜底直写一次，覆盖"信号未驱动"的边界（双保险，
    // 对位基准 tracker 在 shutdown 也会对 modified working copies 再做一次 backup）。
    WorkingCopyBackupTracker::instance().joinBackups();
    if (m_editorService)
    {
        auto &backup = WorkingCopyBackupService::instance();
        for (QWidget *view : m_parts.editor->widgets())
        {
            // 对位基准：由 IWorkingCopy.backup() 提供内容，壳不认具体编辑器类型。
            // 老手写文本编辑器退役后，Scintilla 等 provider 统一经 workingCopyFor 暴露工作副本。
            QString viewType;
            IResourceEditorInput ref;
            if (!m_editorService->refForView(view, &viewType, &ref))
                continue;
            IWorkingCopy *copy = m_editorService->workingCopyFor(ref);
            if (!copy || !copy->isDirty())
                continue;
            const IWorkingCopyIdentifier id{viewType.isEmpty() ? copy->identifier().typeId : viewType, ref.resource};
            backup.backup(id, copy->backupContent());
        }
    }

    // 关闭路径经 ILifecycleService.shutdown() 触发 onWillShutdown（订阅者=saveState，
    // 对位官方 onWillShutdown 的 storage/settings flush 位置）。无服务时（bare headless）
    // 直接落盘兜底。不再写 session 快照文件——VSCode 没有那种单一 hub 文件。
    if (m_lifecycleService)
        m_lifecycleService->shutdown();
    else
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

void Workbench::restoreEditors()
{
    // 编辑器页签清单存在 workspace 存储（对位基准 editorpart.state）。仅在 full 档重建：
    // off/layout 档按原语义只还原窗口与面板、不读数据；full 档才是"恢复工作现场"。
    // 与 restoreWorkspaceData/data.workspace.restore 同档，避免只回文档不回数据。
    const QString mode = configuration()
                             .scopedValue(nextpilot::plotscope::configuration::ConfigurationScope::Application,
                                          QStringLiteral("startup.recovery"), QStringLiteral("layout"))
                             .toString();
    if (mode != QStringLiteral("full") || !m_editorService)
        return;
    auto *state = storage();
    if (!state)
        return;
    const QJsonObject editorState = state->getObject(kEditorStateKey, StorageScope::Workspace);
    const QJsonArray editors = editorState.value(QStringLiteral("editors")).toArray();
    for (const QJsonValue &value : editors)
    {
        const QJsonObject entry = value.toObject();
        const QString viewType = entry.value(QStringLiteral("viewType")).toString();
        const QString resource = entry.value(QStringLiteral("resource")).toString();
        if (viewType.isEmpty() || resource.isEmpty())
            continue;
        workbench::IResourceEditorInput ref;
        ref.resource = resource;
        ref.mime = entry.value(QStringLiteral("mime")).toString();
        ref.label = QFileInfo(resource).fileName();
        m_editorService->openEditor(viewType, ref);
    }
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
                configuration().scopedValue(ConfigurationScope::Window, QStringLiteral("ui.sideBar.width"));
            if (sideWidth.isValid())
                m_parts.sidebar->setWidth(sideWidth.toInt());
            // 有上次保存的布局就尊重它：adsLayout 已恢复，比例在里面；此时再套
            // 默认 72:28 会把用户上次拖动的比例抹掉。只有首次运行才用默认比例。
            if (!hasSavedState())
                m_layout->applyProportions(m_parts.editor.get());
            // 坏快照的修复在同一拍做：此刻窗口已拿到真实几何，方位判定与"贴边"归位
            // 才有落点（恢复期间 ADS 的 area 树还没定尺寸，那时归位会被覆盖）。
            if (m_layoutNeedsRepair)
            {
                m_layoutNeedsRepair = false;
                m_parts.editor->ensureCentralArea();
                if (m_layout->rehomeRegionDocks())
                    m_layout->applyProportions(m_parts.editor.get());
            }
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
        // 对位基准 WorkingCopyBackupTracker.restoreBackups：重启后把崩溃前未保存的
        // working copy 重开成编辑器并 resolve 回填内容——"重开会话"界面流程。
        WorkingCopyBackupTracker::instance().restoreBackups();
        // 对位基准 editorPart.loadState + restoreEditors：从 workspace 存储重建
        // 上次打开的页签（editorpart.state）。openEditor 对已开的同资源会聚焦复用，
        // 故与上面的备份恢复不会重复建页签。full 档才恢复，见 restoreEditors。
        restoreEditors();
    }
}

void Workbench::applyWorkspaceUiConfig()
{
    if (!m_commandService)
        return;
    auto &settings = configuration();

    const QVariant order = settings.scopedValue(ConfigurationScope::Window, QStringLiteral("ui.activityBar.order"));
    if (order.isValid())
        m_parts.activitybar->setOrder(order.toStringList());
    m_parts.activitybar->rebuild();

    const QVariant activityVisible =
        settings.scopedValue(ConfigurationScope::Window, QStringLiteral("ui.activityBar.visible"));
    if (activityVisible.isValid())
        m_parts.activitybar->setBarVisible(activityVisible.toBool());

    const QVariant sideVisible = settings.scopedValue(ConfigurationScope::Window, QStringLiteral("ui.sideBar.visible"));
    if (sideVisible.isValid())
        m_parts.sidebar->setVisible(sideVisible.toBool());

    const QVariant sideWidth = settings.scopedValue(ConfigurationScope::Window, QStringLiteral("ui.sideBar.width"));
    if (sideWidth.isValid())
        m_parts.sidebar->setWidth(sideWidth.toInt());

    // 底部面板：可见性与高度（与 activityBar/sideBar 同口径，缺键时保持默认布局）。
    const QVariant panelVisible = settings.scopedValue(ConfigurationScope::Window, QStringLiteral("ui.panel.visible"));
    if (panelVisible.isValid())
        m_parts.panel->setBottomPanelVisible(panelVisible.toBool());
    const QVariant panelSize = settings.scopedValue(ConfigurationScope::Window, QStringLiteral("ui.panel.size"));
    if (panelSize.isValid() && panelSize.toInt() > 0)
        m_parts.panel->setPanelHeight(panelSize.toInt());
}

void Workbench::saveWorkspaceUiConfig()
{
    if (!m_commandService)
        return;
    auto &settings = configuration();
    settings.setScopedValue(ConfigurationScope::Window, QStringLiteral("ui.activityBar.order"),
                            m_parts.activitybar->activityIds());
    settings.setScopedValue(ConfigurationScope::Window, QStringLiteral("ui.activityBar.visible"),
                            m_parts.activitybar->barVisible());
    settings.setScopedValue(ConfigurationScope::Window, QStringLiteral("ui.sideBar.visible"),
                            m_parts.sidebar->visible());
    settings.setScopedValue(ConfigurationScope::Window, QStringLiteral("ui.sideBar.width"), m_parts.sidebar->width());
    settings.setScopedValue(ConfigurationScope::Window, QStringLiteral("ui.panel.visible"),
                            m_parts.panel->bottomPanelVisible());
    settings.setScopedValue(ConfigurationScope::Window, QStringLiteral("ui.panel.size"), m_parts.panel->panelHeight());
    saveKeybindingConfig();
}

// ---- IWorkbenchLayoutService（对位 VSCode layoutService.isVisible/setPartHidden）----
// 各 Part 的可见性真源在 Part 自身（ADS dock 由 Layout 管）；这里做 Part → 服务面的映射。
bool Workbench::isVisible(Parts part) const
{
    switch (part)
    {
        case Parts::Sidebar: return m_parts.sidebar ? m_parts.sidebar->visible() : false;
        case Parts::Panel: return m_parts.panel ? m_parts.panel->bottomPanelVisible() : false;
        case Parts::AuxiliaryBar: return m_parts.auxiliaryBar ? m_parts.auxiliaryBar->isVisible() : false;
        case Parts::Activitybar:
            // 活动栏载体是 activity shell 通栏（ensureActivityShell 建的 shellFrame）；
            // 未建（空壳）时与 VSCode 空工作台一致按不可见报。
            return m_parts.activitybar && m_parts.activitybar->shellFrame() &&
                   m_parts.activitybar->shellFrame()->isVisible();
        case Parts::Editor: return true; // 编辑器区恒在（基准 isEditorHidden 仅 ZenMode/空壳语义，本仓未做隐藏）。
        case Parts::Statusbar:
            // QMainWindow statusBar() 在装配时已由 StatusbarPart::attach(statusBar()) 懒建，
            // 这里不会再触发创建；真实读数（对位基准 statusBar.visible context）。
            return statusBar()->isVisible();
    }
    return false;
}

bool Workbench::setPartHidden(bool hidden, Parts part)
{
    const bool before = isVisible(part);
    const bool target = !hidden;
    if (before == target)
        return false;
    switch (part)
    {
        case Parts::Sidebar:
            if (m_parts.sidebar)
                m_parts.sidebar->setVisible(target);
            break;
        case Parts::Activitybar:
            // 对位基准 toggleActivityBarVisibility：活动栏通栏整体显隐。
            if (!m_parts.activitybar || !m_parts.activitybar->shellFrame())
                return false;
            m_parts.activitybar->shellFrame()->setVisible(target);
            break;
        case Parts::Statusbar:
            // 对位基准 toggleStatusbarVisibility：QMainWindow 状态栏显隐。
            statusBar()->setVisible(target);
            break;
        case Parts::Panel: {
            // VSCode 底部面板默认含问题/输出/调试控制台三个 tab（对位
            // builtinWorkbenchViewContributes 的三个内置 view；基准第四 tab Terminal 本仓
            // 无终端实现，不造假 tab，差异登记）。本仓 lazily 建：
            // 首次显示前把三个内置 view 都 openView 出来，否则面板只长出一个 tab，且
            // toggleBottomPanel 找不到 dock 时快捷键表现为"没反应"。下沉到服务实现，
            // 让 Action2 的 run 保持基准语义（accessor.get(layout).isVisible/setPartHidden）。
            // 默认激活 Problems（不是"最后 open 的视图"），故 markers 用 focus=true。
            if (target && m_layout && m_viewsService)
            {
                static const char *kPanelViews[] = {"workbench.panel.output", "workbench.panel.markers",
                                                    "workbench.panel.repl"};
                static const char *kDefaultPanelView = "workbench.panel.markers";
                for (const char *viewId : kPanelViews)
                {
                    const QString id = QString::fromLatin1(viewId);
                    if (!m_layout->pageDock(id))
                        m_viewsService->openView(id, viewId == kDefaultPanelView);
                    else if (viewId == kDefaultPanelView)
                        m_viewsService->openView(id, true); // 已建也置前聚焦 Problems。
                }
            }
            // addDock 可能已让底部容器可见；只有仍与目标不一致时才 toggle，避免首次 Ctrl+J 反向隐藏。
            if (m_parts.panel && isVisible(Parts::Panel) != target)
                m_parts.panel->toggleBottomPanel();
            break;
        }
        case Parts::AuxiliaryBar:
            if (!m_parts.auxiliaryBar)
                return false;
            // 本仓特例：辅助栏位置没有任何视图容器时（空壳），"显示"没有可渲染的区域。
            // 这里不 toggle、直接说明原因，否则会"报已显示、屏幕上什么都没有"。
            if (target && !m_parts.auxiliaryBar->hasViewContainer())
            {
                if (m_parts.statusbar)
                    m_parts.statusbar->showMessage(QStringLiteral("辅助栏没有视图可显示"));
                return false;
            }
            (void)m_parts.auxiliaryBar->toggle();
            break;
        default: return false;
    }
    // 本仓 UX 反馈（VSCode 用 screen-reader alert，本仓用 statusbar）：随服务实现给出，
    // 不进 IWorkbenchLayoutService 接口——Action2 层保持 1:1，不含本仓私有反馈。
    if (m_parts.statusbar && isVisible(part) == target)
    {
        const char *label = part == Parts::Sidebar        ? "侧栏"
                            : part == Parts::Panel        ? "底部面板"
                            : part == Parts::AuxiliaryBar ? "辅助栏"
                            : part == Parts::Activitybar  ? "活动栏"
                            : part == Parts::Statusbar    ? "状态栏"
                                                          : nullptr;
        if (label)
            // label 是 UTF-8 中文字面量：fromLatin1 会出乱码，必须 fromUtf8。
            m_parts.statusbar->showMessage(QStringLiteral("%1已%2").arg(
                QString::fromUtf8(label), target ? QStringLiteral("显示") : QStringLiteral("隐藏")));
    }
    return isVisible(part) != before;
}

bool Workbench::togglePart(Parts part) { return setPartHidden(isVisible(part), part); }

bool Workbench::toggleZenMode()
{
    // 对位基准 zenMode（ZenModeService / layoutState ZEN_MODE_ACTIVE）：进入时隐藏全部
    // 外围 Part、只留编辑器区；退出按进入前记录恢复。基准 zenMode 期间的状态变更不写盘
    // （zenModeIgnore），本仓显隐态走 Part 内存态，天然满足；编辑器区隐藏（基准
    // zenMode.hideEditor）依赖统一编辑器容器，本仓编辑器组是独立 ADS dock，不跟随隐藏。
    if (!m_zenMode)
    {
        m_zenRestore.sidebar = isVisible(Parts::Sidebar);
        m_zenRestore.panel = isVisible(Parts::Panel);
        m_zenRestore.auxiliaryBar = isVisible(Parts::AuxiliaryBar);
        m_zenRestore.activityBar = isVisible(Parts::Activitybar);
        m_zenRestore.statusBar = isVisible(Parts::Statusbar);
        (void)setPartHidden(true, Parts::Sidebar);
        (void)setPartHidden(true, Parts::Panel);
        (void)setPartHidden(true, Parts::AuxiliaryBar);
        (void)setPartHidden(true, Parts::Activitybar);
        (void)setPartHidden(true, Parts::Statusbar);
    }
    else
    {
        (void)setPartHidden(!m_zenRestore.sidebar, Parts::Sidebar);
        (void)setPartHidden(!m_zenRestore.panel, Parts::Panel);
        (void)setPartHidden(!m_zenRestore.auxiliaryBar, Parts::AuxiliaryBar);
        (void)setPartHidden(!m_zenRestore.activityBar, Parts::Activitybar);
        (void)setPartHidden(!m_zenRestore.statusBar, Parts::Statusbar);
    }
    m_zenMode = !m_zenMode;
    if (m_parts.statusbar && !m_zenMode)
        m_parts.statusbar->showMessage(QStringLiteral("Zen 模式已退出"));
    return true;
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
            return commands::contextKeyService().whenExpr(when).evaluate(
                commands::contextKeyService().createOverlay(extra));
        });
    // startup 已为 Action2 键位注册提前建表；这里只兜底未走 startup 的装配路径。
    if (!m_keybindings)
        m_keybindings = std::make_unique<KeybindingsRegistry>();
    QObject::connect(qApp, &QApplication::focusChanged, this, [this](QWidget *from, QWidget *to) {
        updateEditorMultiTabContext();
        // files.autoSave onFocusChange（F13）：焦点离开编辑器时保存。
        if (m_autoSave)
            m_autoSave->onFocusChanged(from, to);
    });

    // 快速访问 provider（对位 VSCode IQuickAccessProvider）：命令 / 快速切换 / 行号 / 符号
    // 几个前缀共用同一套 QuickPick 呈现。候选由 provider 在 provide() 里直接填 picker，
    // accept 也由 provider 注册在 picker 上——壳不再自持面板控件。
    // provider 的唯一注册来源是 QuickAccessRegistry（对位基准 Extensions.Quickaccess）。
    const auto registerQuickAccess =
        [this](const QString &prefix, const QString &placeholder,
               std::function<std::vector<quickinput::IQuickPickItem>(const QString &)> provide) {
            IQuickAccessProviderDescriptor descriptor;
            descriptor.prefix = prefix;
            descriptor.placeholder = placeholder;
            descriptor.ctor = [this, prefix, placeholder, provide]() -> std::unique_ptr<IQuickAccessProvider> {
                return std::make_unique<LambdaQuickAccessProvider>(
                    prefix, placeholder,
                    [this, prefix,
                     provide](quickinput::IQuickPick *picker, const foundation::CancellationToken &,
                              const IQuickAccessProviderRunOptions &options) -> std::unique_ptr<IDisposable> {
                        auto store = std::make_unique<base::DisposableStore>();
                        if (!picker)
                            return store;
                        // 对位基准 updatePickerItems：picker.value 仍含前缀，传给 provider 的是
                        // 去掉前缀后的查询串（"@" / ":" / "%" 这类前缀不参与匹配）。
                        const auto queryOf = [prefix](const QString &value) {
                            return !prefix.isEmpty() && value.startsWith(prefix) ? value.mid(prefix.size()) : value;
                        };
                        // 对位基准 provide()：picker.items 给候选，filter 按输入值重新取候选。
                        picker->setItems(quickinput::toQuickPickInputs(provide(queryOf(picker->value()))));
                        picker->setFilter([provide, queryOf](const QString &value) {
                            return quickinput::toQuickPickInputs(provide(queryOf(value)));
                        });
                        store->add(picker
                                       ->onDidAccept()([this, picker, options](const quickinput::IQuickPickItem &item) {
                                           if (!item.pickable)
                                               return;
                                           // 对位基准：本次打开专属的 handleAccept 优先，其次走工作台分派。
                                           if (options.handleAccept)
                                               options.handleAccept(item, false);
                                           else
                                               (void)activateQuickAccessItem(item);
                                           picker->hide();
                                       })
                                       .release());
                        return store;
                    });
            };
            m_quickAccessRegistrations.push_back(
                QuickAccessRegistry::instance().registerQuickAccessProvider(descriptor));
        };
    registerQuickAccess(QString(), QStringLiteral("按文件名搜索工作区，或快速切换编辑器/面板…"),
                        [this](const QString &query) {
                            std::vector<quickinput::IQuickPickItem> items = buildQuickItems();
                            for (auto &item : buildFileItems(query))
                                items.push_back(std::move(item));
                            return items;
                        });
    // 命令 provider（对位基准 CommandsQuickAccessProvider）：候选取数与 accept 执行归该类，
    // 壳只把命令表 / 键位表 / 菜单贡献点交给它。
    {
        IQuickAccessProviderDescriptor descriptor;
        descriptor.prefix = QStringLiteral(">");
        descriptor.placeholder = QStringLiteral("输入命令名或关键字…");
        descriptor.ctor = [this]() -> std::unique_ptr<IQuickAccessProvider> {
            return std::make_unique<CommandsQuickAccessProvider>(m_commands, m_keybindings.get(), m_menuRegistry);
        };
        m_quickAccessRegistrations.push_back(QuickAccessRegistry::instance().registerQuickAccessProvider(descriptor));
    }
    registerQuickAccess(QStringLiteral(":"), QStringLiteral("输入行号，如 42"),
                        [this](const QString &query) { return buildLineItems(query); });
    registerQuickAccess(QStringLiteral("@"), QStringLiteral("输入符号名，如 setupUi"), [this](const QString &query) {
        return filterPickItemsByQuery(buildSymbolItems(query), query);
    });
    registerQuickAccess(
        QStringLiteral("#"), QStringLiteral("输入符号名，在工作区所有文件中搜索"),
        [this](const QString &query) { return filterPickItemsByQuery(buildWorkspaceSymbolItems(query), query); });
    registerQuickAccess(QStringLiteral("%"), QStringLiteral("输入文件名搜索工作区文件"),
                        [this](const QString &query) { return filterPickItemsByQuery(buildFileItems(query), query); });
    registerQuickAccess(QStringLiteral("?"), QStringLiteral("输入文本全文搜索工作区"), [this](const QString &query) {
        return filterPickItemsByQuery(buildTextSearchItems(query), query);
    });

    // 对位基准 SearchService 内建 file provider 登记：由工作台（对应 search contribution）
    // 经 registerSearchResultProvider 注册工作区 file scheme 的 file/text provider，
    // 使 provider 表与 register API 在运行时有真实消费者（非测试专用死壳）。
    {
        static WorkspaceSearchResultProvider builtinProvider;
        m_searchProviderRegistration = SearchService::instance().registerSearchResultProvider(
            QStringLiteral("file"), SearchProviderType::File, &builtinProvider);
        // 文本 provider 用另一张表登记（同实例，按 type 分表，对位基准三张 Map）。
        m_textSearchProviderRegistration = SearchService::instance().registerSearchResultProvider(
            QStringLiteral("file"), SearchProviderType::Text, &builtinProvider);
    }

    registerShellCommands();

    struct DefaultBinding
    {
        const char *id;
        const char *sequence;
        const char *when;
    };
    static const DefaultBinding kDefaults[] = {
        {"workbench.action.showCommands", "Ctrl+Shift+P", ""},
        {"workbench.action.quickOpen", "Ctrl+P", ""},
        // 对位基准 fileCommands.ts 的 OpenFileAction（Ctrl+O）：declareShell 只写展示元数据，
        // 派发必须进本键位表，否则窗口内无 QAction 持有者、命令面板也不显示 Ctrl+O。
        {"workbench.action.files.openFile", "Ctrl+O", ""},
        // 对位基准 preferences.contribution.ts 的 OpenSettingsAction（默认键位 ctrl+,）：
        // declareShell 只写了展示元数据，派发要进键位表，否则窗口内没有持有者、命令面板也不显示键位。
        {"workbench.action.openSettings", "Ctrl+,", ""},
        // 三条布局快捷键（toggleSidebarVisibility/toggleAuxiliaryBar/togglePanel）已由
        // 各自 Action2 descriptor 的 shortcut 经 registerAction2 注册进本表，这里不再硬编码。
        {"workbench.action.nextEditor", "Ctrl+Tab", "editor.multiTab"},
        {"workbench.action.closeActiveEditor", "Ctrl+W", "editor.closable"},
        // 对位基准 editorActions.ts NavigateBackAction/NavigateForwardAction 键位 Alt+Left/Right。
        {"workbench.action.navigateBack", "Alt+Left", "editorIsOpen"},
        {"workbench.action.navigateForward", "Alt+Right", "editorIsOpen"},
        {"workbench.action.splitEditor", "Ctrl+\\", ""},
        // 对位 VSCode findController.ts StartFindAction（Ctrl+F）/ StartFindReplaceAction（Ctrl+H）：
        // 两条独立命令（findModel.ts FIND_IDS），由内置编辑器 ps_editor_scintilla 注册，键位在此统一声明。
        // when 对位两条 action 的 precondition：focus || editorIsOpen（findController.ts:569/1007）。
        {"actions.find", "Ctrl+F", "editorTextFocus || editorIsOpen"},
        {"editor.action.startFindReplaceAction", "Ctrl+H", "editorTextFocus || editorIsOpen"},
        // 对位基准 fileCommands.ts / gotoLineQuickAccess.ts / gotoSymbolQuickAccess.ts / editorStatus.ts
        // 的默认键位进 KeybindingsRegistry，使键盘派发生效。
        // when 取空：基准 save/saveAll 不挂 editorTextFocus（焦点在侧栏/画布时照样保存活动编辑器），
        // gotoLine/gotoSymbol 与语言模式本仓无 notebook 前置，保持一致。
        {"workbench.action.files.save", "Ctrl+S", ""},
        {"workbench.action.files.saveAs", "Ctrl+Shift+S", ""},
        {"workbench.action.files.saveAll", "Ctrl+K, Ctrl+S", ""},
        {"workbench.action.gotoLine", "Ctrl+G", ""},
        {"workbench.action.gotoSymbol", "Ctrl+Shift+O", ""},
        {"workbench.action.editor.changeLanguageMode", "Ctrl+K, Ctrl+M", ""},
    };
    for (const DefaultBinding &binding : kDefaults)
        (void)m_keybindings->registerKeybindingRule(
            QString::fromLatin1(binding.id), QString::fromLatin1(binding.sequence), QString::fromLatin1(binding.when));
    // 对位基准 commandsQuickAccess.ts:281 ShowAllCommandsAction 的 secondary:[F1]。
    m_keybindings->registerSecondary(QStringLiteral("workbench.action.showCommands"), QStringLiteral("F1"));
    // 对位 StartFindReplaceAction 的 mac variable：Cmd+Alt+F（findController.ts:1011）。
    // 本仓 registerKeybindingRule 无平台条件字段（已登记例外），以 secondary 承载 mac 变体。
    m_keybindings->registerSecondary(QStringLiteral("editor.action.startFindReplaceAction"),
                                     QStringLiteral("Ctrl+Alt+F"));

    const QStringList activities = m_parts.activitybar->activityIds();
    for (int i = 0; i < activities.size() && i < 9; ++i)
        (void)m_keybindings->registerKeybindingRule(QStringLiteral("activity.activate.%1").arg(activities.at(i)),
                                                    QStringLiteral("Ctrl+%1").arg(i + 1));

    applyKeybindingConfig();
    rebuildKeybindingActions();
    // 键位与命令元数据齐了才能装配空组水印（条目的键位文本源自此表）。
    applyEditorWatermark();
    qApp->installEventFilter(this);
}

void Workbench::applyEditorWatermark()
{
    // 对位 VSCode `EditorGroupWatermark`（editorGroupWatermark.ts:250-330）：
    //   ① workspaceEntries 按 filterEntries 三重过滤（when 上下文 / 命令已注册 / 有键位）；
    //   ② 不足 MINIMUM_ENTRIES 时从 otherEntries 过滤后 shuffle 补足；
    //   ③ 点击走同一条 executeCommand，不另建命令通道；
    //   ④ `workbench.tips.enabled` 为 false 时 render() 早退：只清空快捷键条目，字标仍在。
    if (!m_parts.editor || !m_commands || !m_keybindings)
        return;
    m_parts.editor->setWatermarkCommandHandler([this](const QString &id) { (void)executeCommand(id); });
    // 字标两套资源随主题走（基准 CSS 的 letterpress-light/dark）。
    m_parts.editor->setWatermarkScheme(m_theme ? m_theme->type() : theme::ColorScheme::DARK);

    // 与其它已声明设置项同一读法：经 IConfigurationService::getValue 按声明作用域取
    // （含默认值），不直连底层键值存储，避免作用域前缀不一致时静默读空。
    const bool tipsEnabled = m_configurationSpecs
                                 ? m_configurationSpecs->getValue(QStringLiteral("workbench.tips.enabled")).toBool(true)
                                 : true;
    // 开关变化要当场生效（基准订阅 onDidChangeConfiguration + affectsConfiguration）：
    // 设置页写入与 settings.json 外部重载都经这条通道，只订阅一次。
    if (m_configurationSpecs && !m_watermarkConfigSubscription)
    {
        m_watermarkConfigSubscription =
            m_configurationSpecs->onDidChangeConfiguration([this](const ConfigurationChangeEvent &event) {
                if (event.affectsConfiguration(QStringLiteral("workbench.tips.enabled")))
                    applyEditorWatermark();
            });
    }

    struct WatermarkCandidate
    {
        QString command;
        QString label;
        QString icon;
    };
    // 对位基准 baseEntries/workspaceEntries。Open Chat 由 owner 裁定暂缓（按需再加入），
    // 暂缓项不登记进本表：一旦登记，命令注册后就会自动出现在水印上。
    const QList<WatermarkCandidate> workspaceEntries = {
        {QStringLiteral("workbench.action.showCommands"), QStringLiteral("显示所有命令"),
         QStringLiteral("listSelection")},
    };
    // 对位基准 otherEntries：声明顺序即基准顺序，随机性只来自 shuffle，不来自这里的排序。
    const QList<WatermarkCandidate> otherEntries = {
        {QStringLiteral("workbench.action.quickOpen"), QStringLiteral("转到文件"), QStringLiteral("goToFile")},
        {QStringLiteral("workbench.action.findInFiles"), QStringLiteral("在文件中查找"), QStringLiteral("search")},
        {QStringLiteral("workbench.action.debug.start"), QStringLiteral("开始调试"), QStringLiteral("debug_continue")},
        {QStringLiteral("workbench.action.terminal.toggleTerminal"), QStringLiteral("切换终端"),
         QStringLiteral("terminal")},
        {QStringLiteral("workbench.action.openSettings"), QStringLiteral("打开设置"), QStringLiteral("settings")},
    };

    // 基准 filterEntries：when 上下文 → `CommandsRegistry.getCommand` → `lookupKeybinding`。
    // 本仓条目都没有 when（基准里只有 Open Chat/Open File 一类带 when），前一条无输入可判。
    // 「命令已注册」必须用 hasHandler（= 基准 getCommand 有值）；用展示元数据判存会把
    // 只声明了 title/icon 的命令当成可执行，水印上出现点不动的死按钮。
    const auto collect = [this](const QList<WatermarkCandidate> &candidates) {
        QList<WatermarkEntry> entries;
        for (const WatermarkCandidate &candidate : candidates)
        {
            if (!m_commands->hasHandler(candidate.command))
                continue;
            const QString keys = m_keybindings->sequenceFor(candidate.command);
            if (keys.isEmpty())
                continue;
            WatermarkEntry entry;
            entry.command = candidate.command;
            entry.label = candidate.label;
            entry.keybinding = keys;
            entry.icon = renderThemeIcon({candidate.icon, std::nullopt});
            entries.append(entry);
        }
        return entries;
    };

    constexpr int kMinimumEntries = 3; // 基准 EditorGroupWatermark.MINIMUM_ENTRIES
    QList<WatermarkEntry> entries = tipsEnabled ? collect(workspaceEntries) : QList<WatermarkEntry>();
    if (tipsEnabled && entries.size() < kMinimumEntries)
    {
        QList<WatermarkEntry> additional = collect(otherEntries);
        // 基准 `shuffle(additionalEntries)`：Fisher-Yates，随机源取全局生成器。
        for (int i = additional.size() - 1; i > 0; --i)
            additional.swapItemsAt(i, QRandomGenerator::global()->bounded(i + 1));
        const int need = kMinimumEntries - entries.size();
        for (int i = 0; i < need && i < additional.size(); ++i)
            entries.append(additional.at(i));
    }
    m_parts.editor->setWatermarkEntries(entries);
}

bool Workbench::runShellAction(const QString &op, QString *error)
{
    // 保存类命令的公共前半段：untitled 资源（新建未落盘）没有磁盘位置，保存语义即另存为
    // （对位基准 AbstractTextResourceEditorInput.doSave 的 untitled 分支）——先取目标再落盘。
    // 返回 false 表示用户取消（命令已消费，不算失败）。
    auto promptSaveTarget = [this](const EditorInputPtr &input, IResourceEditorInput *ref) -> bool {
        if (!input || !ref)
            return false;
        IResourceEditorInput candidate = input->resource();
        if (hasCapability(input->capabilities(), EditorInputCapabilities::Untitled))
        {
            // 默认名取页签 label（"新绘图 N"）+ 资源已有后缀：untitled:新绘图 N.psplot → 新绘图 N.psplot。
            const QString suffix = QFileInfo(candidate.resource).suffix();
            QString suggested = candidate.label.isEmpty() ? candidate.resource : candidate.label;
            if (!suffix.isEmpty() && !suggested.endsWith(QLatin1Char('.') + suffix, Qt::CaseInsensitive))
                suggested += QLatin1Char('.') + suffix;
            candidate.resource = suggested;
        }
        // 取目标走 IFileDialogService.showSaveDialog（同 file.screenshot）：defaultUri 承载建议文件名，
        // 不直连 QFileDialog（对位 vs/workbench/contrib/files/browser/fileCommands.ts
        // SAVE_FILE_AS_COMMAND_ID 经 IFileDialogService 取 saveUri）。
        if (!m_fileDialogService)
            return false;
        dialogs::ISaveDialogOptions options;
        options.title = QStringLiteral("另存为");
        options.defaultUri = foundation::URI::file(candidate.resource);
        const std::optional<foundation::URI> picked = m_fileDialogService->showSaveDialog(options);
        if (!picked || picked->path().isEmpty())
            return false;
        *ref = candidate;
        ref->resource = picked->path();
        ref->label = QFileInfo(ref->resource).fileName();
        return true;
    };

    // shell 命令 op → GUI 动作的集中分派（命令层无代码，这里是工作台的 UI 实现）。
    if (op == QStringLiteral("workbench.action.reopenWithEditor"))
    {
        // 对位 VSCode `workbench.action.reopenWithEditor`（editorCommands.ts:935-1010）：
        // 候选由 OpenWithEditorPicker 提供（QuickPick），选完以该编辑器重开当前页签。
        // 默认只当场切换、**不改关联**；只有 picker 内齿轮项才写（对位基准 override 语义）。
        if (!m_editorService || !m_openWithPicker)
            return false;
        EditorGroupModel *model = m_parts.editor->activeGroupModel();
        const EditorInputPtr input = model ? model->activeEditor() : EditorInputPtr();
        if (!input)
            return false;
        const IResourceEditorInput ref = input->resource();
        const QString currentViewType = m_editorService->editorViewTypeFor(ref);

        // 无任何候选时命令不可用（issue 目标）：picker 的候选为空则返回 false。
        if (m_editorResolver && m_editorResolver->getEditors(ref).isEmpty())
            return false;

        const auto result = m_openWithPicker->pick(ref, {}, currentViewType);
        if (result.viewType.isEmpty())
            return true; // 用户取消：命令已消费，不报错
        const QString pickedViewType = result.viewType;

        // 替换而不是并存：先按所选编辑器打开新页签，再关掉旧页签（对位基准 replaceEditors）。
        // 顺序不能反：若旧页签是该停靠区的最后一个，先关会把整个编辑区（ADS dock area）销毁，
        // 再新建的页签会落到错误的停靠位置，中央区布局被打散（侧栏被撑满、编辑区缩到角落）。
        // 先开后关能保证任何时刻编辑区至少有一个页签，停靠区不会被回收。
        QWidget *existing = nullptr;
        for (QWidget *view : m_parts.editor->widgets())
        {
            QString viewType;
            IResourceEditorInput viewRef;
            if (m_editorService->refForView(view, &viewType, &viewRef) && viewRef.resource == ref.resource &&
                viewType != pickedViewType)
            {
                existing = view;
                break;
            }
        }
        QWidget *opened = m_editorService->openEditor(pickedViewType, ref);
        if (existing && existing != opened)
            m_parts.editor->closeContent(existing);
        return true;
    }
    if (op == QStringLiteral("workbench.action.files.openFile"))
    {
        // 对位 VSCode workbench.action.files.openFile / Ctrl+O（fileCommands.ts）：
        // 命令层经 IFileDialogService.pickFileAndOpen 弹原生文件对话框，选中 URI 后由
        // openFilesHandler 经 IEditorService 打开（同一 handle 在构造函数注入）。
        if (!m_fileDialogService)
            return false;
        dialogs::IPickAndOpenOptions options;
        const QString root = workspaceFolder();
        if (!root.isEmpty())
            options.defaultUri = foundation::URI::file(root);
        m_fileDialogService->pickFileAndOpen(options);
        return true;
    }
    if (op == QStringLiteral("workbench.action.files.save"))
    {
        // 对位 VSCode fileCommands.ts saveSelectedEditors：命令层取 activeGroup.activeEditor，
        // 再经 IEditorService.save 转发到 EditorInput.save（保存语义归输入，不是 provider）。
        // 聚焦页签决定 group，默认落到活动组。
        QWidget *focus = QApplication::focusWidget();
        int group = -1;
        group = focus && m_parts.editor->containsFocus(focus) ? m_parts.editor->groupIndexOfContent(focus)
                                                              : m_parts.editor->activeGroupIndex();
        EditorGroupModel *model = nullptr;
        model = group >= 0 ? m_parts.editor->groupModel(group) : nullptr;
        const EditorInputPtr input = model ? model->activeEditor() : EditorInputPtr();
        if (input && m_editorService)
        {
            // 未落盘文档先另存为：它的资源是 untitled 身份，写不出文件。
            if (hasCapability(input->capabilities(), EditorInputCapabilities::Untitled))
            {
                IResourceEditorInput ref;
                if (!promptSaveTarget(input, &ref))
                    return true;
                return m_editorService->saveAs(input, ref) != nullptr;
            }
            const bool ok = m_editorService->save(input);
            if (ok)
                SearchService::instance().clearCache(); // 保存后文件树/内容变化 → 搜索缓存失效（对位基准 clearCache）
            return ok;
        }
        return false; // 无活动编辑器：不吞命令，交给上层报错。
    }
    if (op == QStringLiteral("workbench.action.files.saveAs"))
    {
        // 对位 VSCode fileCommands.ts SAVE_FILE_AS_COMMAND_ID：命令层取 activeGroup.activeEditor，
        // 弹保存对话框取目标，经 IEditorService.saveAs 落盘并返回新资源身份的输入（替换在服务层完成）。
        QWidget *focus = QApplication::focusWidget();
        int group = -1;
        group = focus && m_parts.editor->containsFocus(focus) ? m_parts.editor->groupIndexOfContent(focus)
                                                              : m_parts.editor->activeGroupIndex();
        EditorGroupModel *model = nullptr;
        model = group >= 0 ? m_parts.editor->groupModel(group) : nullptr;
        const EditorInputPtr input = model ? model->activeEditor() : EditorInputPtr();
        if (!input || !m_editorService)
            return false;
        IResourceEditorInput ref;
        if (!promptSaveTarget(input, &ref))
            return true; // 用户取消：不报错，命令已消费（对位基准 save cancelled）。
        return m_editorService->saveAs(input, ref) != nullptr;
    }
    if (op == QStringLiteral("workbench.action.files.saveAll"))
    {
        // 对位 VSCode IEditorService.saveAll → save(getAllModifiedEditors())：
        // 遍历所有组的脏编辑器逐个保存；全部成功返回 true。
        if (!m_editorService)
            return false;
        bool all = true;
        for (int g = 0; g < m_parts.editor->groupCount(); ++g)
        {
            EditorGroupModel *model = m_parts.editor->groupModel(g);
            if (!model)
                continue;
            for (const EditorInputPtr &input : model->getEditors(workbench::EditorsOrder::Sequential))
                if (input && input->isDirty() && !m_editorService->save(input))
                    all = false;
        }
        return all;
    }
    if (op == QStringLiteral("workbench.action.toggleFullScreen"))
    {
        // 对位基准 workbenchActions.ts toggleFullScreen：hostService.toggleFullScreen——
        // 窗口宿主层动作。本仓 Workbench 即 QMainWindow，直接走 Qt 全屏 API；
        // 状态读数由 Customize Layout 的 Full Screen 条目按 isFullScreen() 取。
        if (isFullScreen())
            showNormal();
        else
            showFullScreen();
        return true;
    }
    if (op == QStringLiteral("workbench.action.toggleZenMode"))
    {
        (void)toggleZenMode();
        return true;
    }
    if (op == QStringLiteral("workbench.action.moveSideBarLeft") ||
        op == QStringLiteral("workbench.action.moveSideBarRight"))
    {
        // 对位基准 MoveSidebarLeftAction / MoveSidebarRightAction（layoutActions.ts:123/131）：
        // 已在目标侧是幂等空操作（Layout::moveSidebar 内部判定）。
        if (!m_layout)
            return false;
        return m_layout->moveSidebar(op == QStringLiteral("workbench.action.moveSideBarLeft"));
    }
    if (op == QStringLiteral("workbench.action.alignQuickInputTop") ||
        op == QStringLiteral("workbench.action.alignQuickInputCenter"))
    {
        // 对位基准 alignQuickInputTop/Center（layoutActions.ts:1343/1359）：改 quickInput.alignment。
        auto *quickInput = m_services ? m_services->accessor().get(quickinput::Extensions::QuickInputService) : nullptr;
        if (!quickInput)
            return false;
        quickInput->setCentered(op == QStringLiteral("workbench.action.alignQuickInputCenter"));
        return true;
    }
    if (op == QStringLiteral("workbench.action.customizeLayout"))
    {
        // 对位 VSCode layoutActions.ts CustomizeLayoutAction.run：点标题栏布局图标弹
        // "Customize Layout" QuickPick——title + hideInput + Restore Defaults/Close 按钮；
        // 分组条目一比一（Visibility 5 项带行内 eye 按钮 / Primary Side Bar Position /
        // Quick Input Position / Modes）。Menu Bar（本仓无菜单栏概念）、Panel Alignment 与
        // Layout Density（ADS 面板区宽度无独立控制、无 Modern UI density 状态）不挂，
        // 承载差异记录在 PR。面板已开时再点是关闭（对位 _currentQuickPick → hide）。
        auto *quickInput = m_services ? m_services->accessor().get(quickinput::Extensions::QuickInputService) : nullptr;
        if (!quickInput)
            return false;
        if (m_customizeLayoutPick)
        {
            m_customizeLayoutPick->hide(); // onDidHide 回调里释放成员
            return true;
        }

        // 条目按当前状态实时构建（对位基准 getItems(contextKeyService)：active 态由
        // context 评估；本仓状态源是 Part 显隐 / Layout 侧栏位置 / 窗口态）。
        // label 组装对位基准 toQuickPickItem：行首 `$(visualIcon)` + 文本；toggle 项行内
        // eye/eyeClosed 按钮（alwaysVisible=false，悬停显示）；option 项 active 时行尾 `$(check)`。
        auto buildItems = [this, quickInput]() -> std::vector<quickinput::QuickPickInput> {
            using quickinput::IQuickPickItem;
            using quickinput::IQuickPickSeparator;
            // toggle 项（对位 CreateToggleLayoutItem）：activeIcon=eye / inactiveIcon=eyeClosed，
            // ariaLabel（本仓按钮 tooltip）= "选择以隐藏/选择以显示"。
            auto toggleItem = [](const QString &id, const QString &label, const QString &visualIcon, bool active) {
                IQuickPickItem item;
                item.id = id;
                item.label = QStringLiteral("$(%1) %2").arg(visualIcon, label);
                item.alwaysShow = true;
                quickinput::IQuickInputButton btn;
                btn.label = QString(); // 基准行内按钮 icon-only（tooltip 承载 aria 语义）
                btn.iconClass = active ? QStringLiteral("eye") : QStringLiteral("eyeClosed");
                btn.tooltip = active ? QStringLiteral("选择以隐藏") : QStringLiteral("选择以显示");
                btn.alwaysVisible = false; // 对位基准 alwaysVisible:false：悬停/当前行显示
                item.buttons = {btn};
                return item;
            };
            // option 项（对位 CreateOptionLayoutItem）：activeIcon=check、active 时 label 行尾 `$(check)`。
            auto optionItem = [](const QString &id, const QString &label, const QString &visualIcon, bool active) {
                IQuickPickItem item;
                item.id = id;
                item.label = QStringLiteral("$(%1) %2").arg(visualIcon, label);
                if (active)
                    item.label += QStringLiteral(" $(check)");
                item.alwaysShow = true;
                return item;
            };
            auto separator = [](const QString &label) {
                IQuickPickSeparator sep;
                sep.label = label;
                return sep;
            };

            // 行首 visualIcon 随侧栏位置取向（对位基准 isContextualLayoutVisualIcon：
            // whenA(sideBar.location=left) ? iconA : iconB）。
            const bool sidebarLeft = !m_layout || !m_layout->isSidebarRight();
            const QString iconActivityBar =
                sidebarLeft ? QStringLiteral("layoutActivitybarLeft") : QStringLiteral("layoutActivitybarRight");
            const QString iconSideBar =
                sidebarLeft ? QStringLiteral("layoutSidebarLeft") : QStringLiteral("layoutSidebarRight");
            const QString iconAuxiliaryBar =
                sidebarLeft ? QStringLiteral("layoutSidebarRight") : QStringLiteral("layoutSidebarLeft");

            std::vector<quickinput::QuickPickInput> items;
            items.push_back(separator(QStringLiteral("可见性"))); // 对位 'toggleVisibility'
            items.push_back(toggleItem(QStringLiteral("workbench.action.toggleActivityBarVisibility"),
                                       QStringLiteral("活动栏"), iconActivityBar, isVisible(Parts::Activitybar)));
            items.push_back(toggleItem(QStringLiteral("workbench.action.toggleSidebarVisibility"),
                                       QStringLiteral("侧边栏"), iconSideBar, isVisible(Parts::Sidebar)));
            items.push_back(toggleItem(QStringLiteral("workbench.action.toggleAuxiliaryBar"), QStringLiteral("辅助栏"),
                                       iconAuxiliaryBar, isVisible(Parts::AuxiliaryBar)));
            items.push_back(toggleItem(QStringLiteral("workbench.action.togglePanel"), QStringLiteral("底部面板"),
                                       QStringLiteral("panel"), isVisible(Parts::Panel)));
            items.push_back(toggleItem(QStringLiteral("workbench.action.toggleStatusbarVisibility"),
                                       QStringLiteral("状态栏"), QStringLiteral("layoutStatusbar"),
                                       isVisible(Parts::Statusbar)));
            if (m_layout)
            {
                items.push_back(separator(QStringLiteral("主侧栏位置"))); // 'sideBarPosition'
                items.push_back(optionItem(QStringLiteral("workbench.action.moveSideBarLeft"), QStringLiteral("左侧"),
                                           QStringLiteral("layoutSidebarLeft"), !m_layout->isSidebarRight()));
                items.push_back(optionItem(QStringLiteral("workbench.action.moveSideBarRight"), QStringLiteral("右侧"),
                                           QStringLiteral("layoutSidebarRight"), m_layout->isSidebarRight()));
            }
            items.push_back(separator(QStringLiteral("快速输入位置"))); // 'quickOpen'
            items.push_back(optionItem(QStringLiteral("workbench.action.alignQuickInputTop"), QStringLiteral("顶部"),
                                       QStringLiteral("arrowUp"), !quickInput->isCentered()));
            items.push_back(optionItem(QStringLiteral("workbench.action.alignQuickInputCenter"), QStringLiteral("居中"),
                                       QStringLiteral("circle"), quickInput->isCentered()));
            items.push_back(separator(QStringLiteral("模式"))); // 'layoutModes'
            items.push_back(optionItem(QStringLiteral("workbench.action.toggleFullScreen"), QStringLiteral("全屏"),
                                       QStringLiteral("screenFull"), isFullScreen()));
            items.push_back(optionItem(QStringLiteral("workbench.action.toggleZenMode"), QStringLiteral("Zen 模式"),
                                       QStringLiteral("target"), m_zenMode));
            return items;
        };

        const quickinput::IQuickInputButton resetButton{QStringLiteral("discard"), QStringLiteral("恢复默认布局"),
                                                        QString(), true};
        const quickinput::IQuickInputButton closeButton{QStringLiteral("close"), QStringLiteral("关闭"), QString(),
                                                        true};

        // shared_ptr 保活（同 interactivePick 口径）：成员持有、onDidHide 释放。
        std::shared_ptr<quickinput::IQuickPick> pick(quickInput->createQuickPick(true));
        pick->setItems(buildItems());
        pick->setHideInput(true); // 对位基准 quickPick.hideInput：面板即菜单，无过滤语义
        pick->setTitle(QStringLiteral("Customize Layout"));
        pick->setButtons({resetButton, closeButton});

        // 点行/Enter = accept：执行命令后面板关闭（基准 canAcceptInBackground=false 同语义）。
        pick->onDidAccept()([this](const quickinput::IQuickPickItem &item) {
            QString error;
            (void)executeCommand(item.id, &error);
        });
        // 行内 eye 按钮：执行命令且面板保持打开，条目按新状态重建
        // （对位基准 onDidTriggerItemButton + onDidChangeContext 刷新）。
        pick->onDidTriggerItemButton()([this, pick, buildItems](const quickinput::IQuickPickItemButtonEvent &event) {
            QString error;
            (void)executeCommand(event.item.id, &error);
            pick->setItems(buildItems());
        });
        // 窗口级按钮：Restore Defaults / Close（对位基准 onDidTriggerButton）。
        // 恢复序列对位基准 resetSetting 列表：活动栏/状态栏/面板显隐复位、侧栏回左、
        // 快速输入回顶部；alignPanelCenter 本仓无承载（跳过），menuBar/density 不适用。
        pick->onDidTriggerButton()([this, pick, buildItems, resetButton](const quickinput::IQuickInputButton &button) {
            if (button.iconClass != resetButton.iconClass)
            {
                pick->hide(); // close
                return;
            }
            if (!isVisible(Parts::Activitybar))
                (void)setPartHidden(false, Parts::Activitybar);
            if (!isVisible(Parts::Statusbar))
                (void)setPartHidden(false, Parts::Statusbar);
            if (!isVisible(Parts::Panel))
                (void)setPartHidden(false, Parts::Panel);
            if (m_layout && m_layout->isSidebarRight())
                (void)m_layout->moveSidebar(true);
            (void)executeCommand(QStringLiteral("workbench.action.alignQuickInputTop"));
            pick->setItems(buildItems());
        });
        pick->onDidHide()([this]() { m_customizeLayoutPick.reset(); });

        m_customizeLayoutPick = std::move(pick);
        m_customizeLayoutPick->show();
        return true;
    }
    if (op == QStringLiteral("workbench.action.showCommands"))
    {
        showCommandPalette();
        return true;
    }
    if (op == QStringLiteral("workbench.action.quickOpen"))
    {
        showQuickSwitch();
        return true;
    }
    // 阶段3：view.toggleSideBar/auxZone/Panel 三条已迁到 VSCode Action2
    // （workbench.action.toggleSidebarVisibility/toggleAuxiliaryBar/togglePanel），
    // handler 在其 run(accessor) 内经 IWorkbenchLayoutService 完成，此处不再重复分派。
    if (op == QStringLiteral("workbench.action.nextEditor"))
    {
        const int count = m_parts.editor->widgets().size();
        if (count <= 0)
            return true;
        const int current = qMax(0, m_parts.editor->currentIndex());
        m_parts.editor->activateIndex((current + 1) % count);
        return true;
    }
    if (op == QStringLiteral("workbench.action.closeActiveEditor"))
    {
        // 对位基准 HistoryService 监听 onDidCloseEditor 记入最近关闭，供 reopenLastClosedEditor。
        if (m_editorService)
        {
            const QList<QWidget *> views = m_parts.editor->widgets();
            const int idx = m_parts.editor->currentIndex();
            if (idx >= 0 && idx < views.size())
            {
                QString viewType;
                IResourceEditorInput ref;
                if (m_editorService->refForView(views.at(idx), &viewType, &ref))
                    HistoryService::instance().notifyClosed(viewType, ref);
            }
        }
        if (!m_parts.editor->closeCurrent())
            m_parts.statusbar->showMessage(QStringLiteral("当前页签不可关闭"));
        return true;
    }
    // 批量关闭（对位基准 editorCommands.ts:55-62）：由页签右键 EditorTitleContext 消费。
    // 返回实际关闭数，0 表示没有可关页签——给一条反馈，避免点了像死键。
    if (op == QStringLiteral("workbench.action.closeOtherEditors") ||
        op == QStringLiteral("workbench.action.closeEditorsToTheRight") ||
        op == QStringLiteral("workbench.action.closeUnmodifiedEditors") ||
        op == QStringLiteral("workbench.action.closeEditorsInGroup"))
    {
        int closed = 0;
        if (op == QStringLiteral("workbench.action.closeOtherEditors"))
            closed = m_parts.editor->closeOtherTabs();
        else if (op == QStringLiteral("workbench.action.closeEditorsToTheRight"))
            closed = m_parts.editor->closeTabsToRight();
        else if (op == QStringLiteral("workbench.action.closeUnmodifiedEditors"))
            closed = m_parts.editor->closeSavedTabs();
        else
            closed = m_parts.editor->closeAllTabs();
        if (closed == 0)
            m_parts.statusbar->showMessage(QStringLiteral("没有可关闭的编辑器"));
        return true;
    }
    // 对位基准 editorActions.ts:1467/1502/1539/1694 的编辑器导航命令。
    if (op == QStringLiteral("workbench.action.navigateBack"))
    {
        HistoryService::instance().goBack();
        return true;
    }
    if (op == QStringLiteral("workbench.action.navigateForward"))
    {
        HistoryService::instance().goForward();
        return true;
    }
    if (op == QStringLiteral("workbench.action.navigateLast"))
    {
        // 对位基准 NavigatePreviousAction（editorActions.ts:1537-1550）：id 沿用 navigateLast，
        // 执行体是 goPrevious(GoFilter.NONE)，在最近两个导航点间 toggle，不是 goLast。
        HistoryService::instance().goPrevious(GoFilter::None);
        return true;
    }
    if (op == QStringLiteral("workbench.action.reopenClosedEditor"))
    {
        if (!HistoryService::instance().reopenLastClosedEditor())
            m_parts.statusbar->showMessage(QStringLiteral("没有可重新打开的编辑器"));
        return true;
    }
    if (op == QStringLiteral("workbench.action.splitEditor"))
    {
        if (!m_parts.editor->splitGroup())
            m_parts.statusbar->showMessage(QStringLiteral("当前无法拆分编辑器组"));
        return true;
    }
    if (op == QStringLiteral("workbench.action.openGlobalKeybindings"))
    {
        openKeybindingDialog();
        return true;
    }
    if (op.startsWith(QStringLiteral("activity.activate.")))
    {
        const QString activityId = op.mid(QStringLiteral("activity.activate.").size());
        m_parts.activitybar->activate(activityId, nextpilot::plotscope::workbench::ActivitybarPart::RibbonSync::Yes);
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
        // 保存目标走 IFileDialogService.showSaveDialog（对位基准 dialogs.ts ISaveDialogOptions.defaultUri
        // 承载建议文件名），不直连 QFileDialog；默认名取 activeGroup.activeEditor 的资源 label
        // （与上面 saveAs 同口径），无活动编辑器时退回命令自身 label「整个窗口」。
        QWidget *focus = QApplication::focusWidget();
        int group = focus && m_parts.editor->containsFocus(focus) ? m_parts.editor->groupIndexOfContent(focus)
                                                                  : m_parts.editor->activeGroupIndex();
        EditorGroupModel *model = group >= 0 ? m_parts.editor->groupModel(group) : nullptr;
        const EditorInputPtr input = model ? model->activeEditor() : EditorInputPtr();
        const QString label = input ? input->resource().label : QString();
        const QString commandLabel = QStringLiteral("整个窗口");
        const QString suggested =
            (label.isEmpty() ? commandLabel : label + QStringLiteral(" - ") + commandLabel) + QStringLiteral(".png");
        if (!m_fileDialogService)
            return false;
        dialogs::ISaveDialogOptions options;
        options.title = QStringLiteral("截图");
        options.filters = QList<dialogs::FileFilter>{{{QStringLiteral("*.png")}, QStringLiteral("PNG 图片")}};
        options.defaultUri = foundation::URI::file(suggested);
        const std::optional<foundation::URI> picked = m_fileDialogService->showSaveDialog(options);
        if (!picked || picked->path().isEmpty())
            return true; // 用户取消：命令已消费，静默（对位基准 save cancelled）。
        const QString target = picked->path();
        const QString name = QFileInfo(target).fileName();
        // 反馈走 INotificationService：成功 info、失败 error（对位基准 notify 通道；错误不落在状态栏）。
        if (grab().save(target))
        {
            if (m_notificationService)
                m_notificationService->info(QStringLiteral("已保存截图：%1").arg(name));
        }
        else if (m_notificationService)
            m_notificationService->error(QStringLiteral("截图保存失败：%1").arg(name));
        return true;
    }
    if (op == QStringLiteral("file.exportSettings"))
    {
        // 保存目标同样走 IFileDialogService.showSaveDialog：建议名 <spec.id>-settings.json，
        // 过滤器 JSON (*.json)；取消静默。
        if (!m_fileDialogService)
            return false;
        dialogs::ISaveDialogOptions options;
        options.title = QStringLiteral("导出设置");
        options.filters = QList<dialogs::FileFilter>{{{QStringLiteral("*.json")}, QStringLiteral("JSON")}};
        options.defaultUri = foundation::URI::file(m_spec.id + QStringLiteral("-settings.json"));
        const std::optional<foundation::URI> picked = m_fileDialogService->showSaveDialog(options);
        if (!picked || picked->path().isEmpty())
            return true;
        const QString path = picked->path();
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
    if (op == QStringLiteral("notifications.showList") || op == QStringLiteral("notifications.hideList"))
    {
        // 对位 vs/workbench/browser/parts/notifications/notificationsCommands.ts:28-29 的
        // SHOW/HIDE_NOTIFICATIONS_CENTER：bell 点击按通知中心可见性切换 command，开合浮层后
        // 同步刷新 bell entry 的 command/showBeak（notificationsStatus.ts:90,92）。
        if (m_notificationsCenter)
        {
            if (op == QStringLiteral("notifications.showList"))
                m_notificationsCenter->show();
            else
                m_notificationsCenter->hide();

            auto &sb = statusbarService();
            const QString id = QStringLiteral("status.notifications");
            workbench::IStatusbarEntry entry = sb.resolvedEntry(id);
            const bool shown = m_notificationsCenter->isShown();
            entry.command = shown ? QStringLiteral("notifications.hideList") : QStringLiteral("notifications.showList");
            entry.showBeak = shown;
            sb.updateEntryProperties(id, entry);
        }
        return true;
    }

    if (op == QStringLiteral("notifications.toggleDoNotDisturbMode"))
    {
        // 对位基准 notificationsCommands.ts:47 ToggleDoNotDisturbAction.run：
        // 切换全局 filter（Off ↔ Error）。NotificationService.setFilter 落库持久化；
        // bell 项与通知中心工具栏经 onDidChangeFilter 自刷新。
        if (auto *concrete = dynamic_cast<notification::NotificationService *>(m_notificationService))
        {
            const bool dnd = concrete->getFilter() == notification::NotificationsFilter::Error;
            concrete->setFilter(dnd ? notification::NotificationsFilter::Off
                                    : notification::NotificationsFilter::Error);
        }
        return true;
    }

    // ---- 状态栏编辑器项点击命令（对位 vs/workbench/browser/parts/editor/editorStatus.ts 的 5 个 Action2
    // + vs/workbench/contrib/accessibility/browser/accessibilityStatus.ts）----
    // 数据源与写入面走 ICodeEditor（Scintilla 覆写，带默认实现不破坏 Fake）；picker 走 IQuickInputService。
    // 每个分支都先取 active editor；无编辑器时按基准给一条提示项后返回。
    auto activeStatusEditor = [this]() -> ICodeEditor * {
        return m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr;
    };
    auto statusQuickInput = [this]() -> quickinput::IQuickInputService * {
        return m_services ? m_services->accessor().get(quickinput::Extensions::QuickInputService) : nullptr;
    };
    // 交互式 picker：用 createQuickPick + onDidAccept/onDidHide 事件，真正等用户选择
    // （对位 VSCode quickInputService.pick 的 Promise 语义）。快捷的 IQuickInputService::pick()
    // 是测试用的同步降级——show 后立即取 activeItem 返回，不能用于 UI 交互，故这里不用它。
    // shared_ptr 保活：回调期间 picker 不能析构；accept/hide 后 reset 释放。
    auto interactivePick = [](quickinput::IQuickInputService *qi, const std::vector<quickinput::QuickPickInput> &picks,
                              const QString &placeholder, std::function<void(const QString &id)> onAccept) {
        if (!qi)
            return;
        std::shared_ptr<quickinput::IQuickPick> picker(qi->createQuickPick(true));
        if (!picker)
            return;
        picker->setItems(picks);
        picker->setPlaceholder(placeholder);
        picker->setMatchOnDescription(true);
        picker->onDidAccept()([picker, onAccept](const quickinput::IQuickPickItem &item) {
            if (onAccept)
                onAccept(item.id);
            picker->hide();
        });
        picker->onDidHide()([picker]() { picker->dispose(); });
        picker->show();
    };
    auto noEditorPick = [interactivePick](quickinput::IQuickInputService *qi) {
        interactivePick(qi, {quickinput::IQuickPickItem{{}, QStringLiteral("当前没有活动的文本编辑器")}},
                        QStringLiteral("提示"), nullptr);
    };

    if (op == QStringLiteral("workbench.action.gotoLine"))
    {
        // 对位 GotoLineAction.run（workbench/contrib/codeEditor/browser/quickaccess/
        // gotoLineQuickAccess.ts:88）：命令本身不弹输入框，只是打开 quick access 并预填
        // ":" 前缀，解析与预览交给 GotoLineQuickAccessProvider（buildLineItems）。
        if (auto *quickInput =
                m_services ? m_services->accessor().get(quickinput::Extensions::QuickInputService) : nullptr)
            quickInput->quickAccess().show(QStringLiteral(":"), quickinput::IQuickAccessOptions{});
        return true;
    }

    if (op == QStringLiteral("workbench.action.gotoSymbol"))
    {
        // 对位 GotoSymbolAction.run：同样只切到 "@" 前缀，候选由 OutlineModel 提供。
        if (auto *quickInput =
                m_services ? m_services->accessor().get(quickinput::Extensions::QuickInputService) : nullptr)
            quickInput->quickAccess().show(QStringLiteral("@"), quickinput::IQuickAccessOptions{});
        return true;
    }

    if (op == QStringLiteral("workbench.action.editor.changeEOL"))
    {
        // 对位 VSCode ChangeEOLAction：pick(LF / CRLF) → pushEOL。
        ICodeEditor *editor = activeStatusEditor();
        quickinput::IQuickInputService *qi = statusQuickInput();
        if (!editor || !editor->hasModel())
        {
            noEditorPick(qi);
            return true;
        }
        quickinput::IQuickPickItem lf, crlf;
        lf.id = QStringLiteral("\n");
        lf.label = QStringLiteral("LF");
        lf.description = QStringLiteral("Line Feed");
        crlf.id = QStringLiteral("\r\n");
        crlf.label = QStringLiteral("CRLF");
        crlf.description = QStringLiteral("Carriage Return Line Feed");
        std::vector<quickinput::QuickPickInput> picks{lf, crlf};
        interactivePick(qi, picks, QStringLiteral("选择行结束符序列"), [this](const QString &id) {
            if (ICodeEditor *e = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr)
                e->setEol(id);
        });
        return true;
    }

    if (op == QStringLiteral("workbench.action.editor.changeEncoding"))
    {
        // 对位 VSCode ChangeEncodingAction：pick(编码列表) → setEncoding。本仓文档内存固定 UTF-8，
        // 编码标识如实切换并显示（真正按编码重解文件超出 minimal，见 setEncoding 说明）。
        ICodeEditor *editor = activeStatusEditor();
        quickinput::IQuickInputService *qi = statusQuickInput();
        if (!editor || !editor->hasModel())
        {
            noEditorPick(qi);
            return true;
        }
        const QList<QPair<QString, QString>> encodings{
            {QStringLiteral("utf8"), QStringLiteral("UTF-8")},
            {QStringLiteral("utf8bom"), QStringLiteral("UTF-8 with BOM")},
            {QStringLiteral("utf16le"), QStringLiteral("UTF-16 LE")},
            {QStringLiteral("utf16be"), QStringLiteral("UTF-16 BE")},
            {QStringLiteral("windows1252"), QStringLiteral("Windows 1252")},
        };
        std::vector<quickinput::QuickPickInput> picks;
        for (const auto &enc : encodings)
        {
            quickinput::IQuickPickItem item;
            item.id = enc.first;
            item.label = enc.second;
            item.description = enc.first;
            picks.push_back(std::move(item));
        }
        // 回调按 id 查回 label（编码显示名），对位基准 encodingSupport.setEncoding(编码 id)。
        QHash<QString, QString> idToLabel;
        for (const auto &enc : encodings)
            idToLabel.insert(enc.first, enc.second);
        interactivePick(qi, picks, QStringLiteral("选择文件编码"), [this, idToLabel](const QString &id) {
            if (ICodeEditor *e = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr)
                e->setEncoding(idToLabel.value(id, id));
        });
        return true;
    }

    if (op == QStringLiteral("workbench.action.editor.changeLanguageMode"))
    {
        // 对位 VSCode ChangeLanguageModeAction：pick(语言列表) → setLanguageId。
        ICodeEditor *editor = activeStatusEditor();
        quickinput::IQuickInputService *qi = statusQuickInput();
        if (!editor || !editor->hasModel())
        {
            noEditorPick(qi);
            return true;
        }
        ILanguageService *languages = m_services ? m_services->accessor().get(Extensions::LanguageService) : nullptr;
        std::vector<quickinput::QuickPickInput> picks;
        if (languages)
        {
            for (const QString &id : languages->getRegisteredLanguageIds())
            {
                quickinput::IQuickPickItem item;
                item.id = id;
                item.label = languages->getLanguageIdByLanguageName(id).isEmpty()
                                 ? id
                                 : languages->getLanguageIdByLanguageName(id);
                if (item.label.isEmpty())
                    item.label = id;
                item.description = id;
                picks.push_back(std::move(item));
            }
        }
        if (picks.empty())
        {
            quickinput::IQuickPickItem plain;
            plain.id = QStringLiteral("plaintext");
            plain.label = QStringLiteral("Plain Text");
            picks.push_back(std::move(plain));
        }
        interactivePick(qi, picks, QStringLiteral("选择语言模式"), [this](const QString &id) {
            if (ICodeEditor *e = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr)
                e->setLanguageId(id);
        });
        return true;
    }

    if (op == QStringLiteral("changeEditorIndentation"))
    {
        // 对位 VSCode showIndentationPicker：pick(缩进宽度/制表符) → setIndentation。
        ICodeEditor *editor = activeStatusEditor();
        quickinput::IQuickInputService *qi = statusQuickInput();
        if (!editor || !editor->hasModel())
        {
            noEditorPick(qi);
            return true;
        }
        struct IndentOption
        {
            int size;
            bool spaces;
            QString label;
        };
        const QList<IndentOption> options{
            {2, true, QStringLiteral("Indent Using 2 Spaces")},
            {4, true, QStringLiteral("Indent Using 4 Spaces")},
            {8, true, QStringLiteral("Indent Using 8 Spaces")},
            {4, false, QStringLiteral("Indent Using Tabs")},
        };
        std::vector<quickinput::QuickPickInput> picks;
        for (const auto &opt : options)
        {
            quickinput::IQuickPickItem item;
            item.id = QStringLiteral("%1:%2").arg(opt.size).arg(opt.spaces ? 1 : 0);
            item.label = opt.label;
            picks.push_back(std::move(item));
        }
        interactivePick(qi, picks, QStringLiteral("选择缩进"), [this](const QString &id) {
            const QStringList parts = id.split(QLatin1Char(':'));
            if (parts.size() == 2)
                if (ICodeEditor *e = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr)
                    e->setIndentation(parts[0].toInt(), parts[1] == QStringLiteral("1"));
        });
        return true;
    }

    if (op == QStringLiteral("showEditorScreenReaderNotification"))
    {
        // 对位 VSCode showEditorScreenReaderNotification：重新弹出"屏幕阅读器优化"通知。
        if (m_notificationService)
        {
            notification::INotification note;
            note.severity = notification::Severity::Info;
            note.message = QStringLiteral("屏幕阅读器优化模式已启用。编辑器已针对屏幕阅读器使用进行优化。");
            auto handle = m_notificationService->notify(note);
            (void)handle;
        }
        return true;
    }

    if (op == QStringLiteral("workbench.actions.view.toggleProblems"))
    {
        // 对位 VSCode Markers.MARKER_SHOW_PANEL_ID：openView(MARKERS_VIEW_ID) 打开 Problems 视图。
        // 本仓用 viewsService.openView('workbench.panel.markers', true) 聚焦（C++ 同步形态差异）。
        if (!m_viewsService)
            return false;
        m_viewsService->openView(QStringLiteral("workbench.panel.markers"), true);
        if (m_parts.panel && !isVisible(Parts::Panel))
            m_parts.panel->toggleBottomPanel();
        return true;
    }

    if (op == QStringLiteral("workbench.action.showAboutDialog"))
    {
        // 身份文案走 IProductConfiguration（19a/19b）：工作台只拼装，不写死产品名或业务用途描述。
        // 展示经 IDialogService（对位基准 DialogService.about() 经 model.show 出队），
        // 由注入的 BrowserDialogHandler 用 QMessageBox 渲染；headless 无 handler 时安全降级。
        const QString aboutName = m_spec.displayName;
        const QString aboutVersion = m_spec.version.isEmpty() ? QString() : QStringLiteral(" v%1").arg(m_spec.version);
        const QString purpose = m_spec.aboutText.isEmpty() ? QString() : QStringLiteral(" — ") + m_spec.aboutText;
        if (m_dialogService)
        {
            dialogs::IPrompt about;
            about.type = dialogs::DialogType::Info;
            about.title = tr("关于 %1").arg(aboutName);
            about.message = aboutName + aboutVersion + purpose;
            m_dialogService->prompt(about);
        }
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
        return commands::contextKeyService().whenExpr(when).evaluate(commands::contextKeyService());
    });
    // 点击状态栏条目即执行其 command（对位 vs/workbench/browser/parts/statusbar/statusbarItem.ts 注入 commandService）。
    m_parts.statusbar->setCommandExecutor([this](const QString &command) { (void)executeCommand(command); });
    m_parts.statusbar->watch(&statusbarService());
}

void Workbench::registerShellCommands()
{
    if (!m_commands)
        return;

    // 命令声明归 actions/contributes（provider=app.shell）；工作台只按 id 挂路由：
    // 不在这里维护命令 id/标题/分类表，避免第二份事实源。
    auto route = [this](const QString &commandId) {
        m_commands->registerCommand(commandId, [this, commandId](const QVariantMap &) {
            QString error;
            if (!runShellAction(commandId, &error))
                throw std::runtime_error(error.isEmpty() ? "shell command failed" : error.toStdString());
            return QVariant(true);
        });
    };

    for (const CommandPresentation &command : m_commands->commandPresentations())
    {
        if (command.provider != QStringLiteral("app.shell") || m_commands->hasHandler(command.id))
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
        if (m_commands->hasHandler(id))
            continue;
        CommandPresentation command;
        command.id = id;
        command.title = QStringLiteral("转到 %1").arg(label);
        command.category = QStringLiteral("导航");
        command.provider = QStringLiteral("app.shell");
        (void)m_commands->addCommandPresentation(command);
        route(id);
        // 对位基准：动态命令显式贡献到 MenuId.CommandPalette，供命令面板按贡献点收集。
        if (m_menuRegistry)
            (void)m_menuRegistry->appendMenuItem(
                nextpilot::plotscope::workbench::MenuId::commandPalette(),
                nextpilot::plotscope::workbench::RibbonMenuItem{id, QString(), QString(), QVariant(), 0,
                                                                QStringLiteral("app.shell")});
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
    commands::ContextKeyService &keys = commands::contextKeyService();
    const bool multiTab = hasFocusedMultiTabEditor();
    const bool closable = m_parts.editor->hasClosableTab();
    if (kEditorMultiTab.getValue(keys) != multiTab)
        kEditorMultiTab.setValue(keys, multiTab);
    if (kEditorClosable.getValue(keys) != closable)
        kEditorClosable.setValue(keys, closable);
    // 对位 VSCode EditorContextKeys.focus / EditorsVisibleContext：焦点在编辑器内、
    // 或编辑器区有任一页签。供 find action 的 when（focus || editorIsOpen）求值。
    const bool textFocus = m_parts.editor->containsFocus(QApplication::focusWidget());
    const bool isOpen = m_parts.editor->hasClosableTab();
    if (editorTextFocusKey().getValue(keys) != textFocus)
        editorTextFocusKey().setValue(keys, textFocus);
    if (editorIsOpenKey().getValue(keys) != isOpen)
        editorIsOpenKey().setValue(keys, isOpen);
}

void Workbench::updateCommandContext()
{
    if (!m_commands)
        return;
    // 键由 owner 声明（RawContextKey），写入工作台共享的上下文键服务。
    commands::ContextKeyService &keys = commands::contextKeyService();
    kActivityActive.setValue(keys, m_parts.activitybar->activeActivity());
    kEditorActive.setValue(keys, m_parts.editor->currentTitle());
    updateEditorMultiTabContext();
    // 上下文变了，Ribbon 上下文页签要跟着收起/展开（只在可见集合变化时重建）。
    m_parts.ribbon->refreshWhenVisible();
    // 上下文变了，按钮的勾选态/可用态也要按新状态重算（页签重建不一定发生）。
    m_parts.ribbon->updateMenus();
    // statuses.when 也按同一上下文快照重算；视图读取面每次 openView 时再求值。
    m_parts.statusbar->refreshVisibility();
}

std::vector<quickinput::IQuickPickItem> Workbench::buildQuickItems() const
{
    std::vector<quickinput::IQuickPickItem> items;

    const QList<QWidget *> central = m_parts.editor->widgets();
    const QStringList centralTitles = m_parts.editor->titles();
    for (int i = 0; i < central.size(); ++i)
    {
        quickinput::IQuickPickItem item;
        item.id = QStringLiteral("quick.editor.%1").arg(i);
        item.label = centralTitles.value(i, QStringLiteral("编辑器 %1").arg(i + 1));
        item.description = QStringLiteral("编辑器");
        item.detail = QStringLiteral("editor central %1").arg(i);
        items.push_back(item);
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
            quickinput::IQuickPickItem item;
            item.id = QStringLiteral("quick.panel.%1.%2").arg(regionKey, QString::number(i));
            item.label = titles.at(i);
            // category 是 UTF-8 中文字面量（"左栏面板"等）：必须 fromUtf8。
            // fromLatin1 会逐字节当 ISO-8859-1 解释，中文变 å·¦æ... 乱码。
            item.description = QString::fromUtf8(entry.category);
            item.detail = regionKey;
            items.push_back(item);
        }
    }

    for (const QString &activityId : m_parts.activitybar->activityIds())
    {
        const ActivityItem spec = m_parts.activitybar->activitySpec(activityId);
        quickinput::IQuickPickItem item;
        item.id = QStringLiteral("quick.activity.%1").arg(activityId);
        item.label = spec.id.isEmpty() ? activityId : spec.label;
        item.description = QStringLiteral("Activity");
        item.detail = activityId;
        items.push_back(item);
    }
    return items;
}

std::vector<quickinput::IQuickPickItem> Workbench::buildLineItems(const QString &query) const
{
    std::vector<quickinput::IQuickPickItem> items;
    // 对位 GotoLineQuickAccessProvider.parsePosition（editor/contrib/quickAccess/browser/
    // gotoLineQuickAccess.ts:156）：
    //   * "::<offset>" 字符偏移模式（负值从文末倒推）
    //   * 普通模式支持 `line,col` / `line:col` / `line#col`，行/列负值都从末尾倒推
    ICodeEditor *editor = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr;
    if (!editor || !editor->hasModel())
        return items;

    const QString input = query.trimmed();
    if (input.isEmpty())
        return items;

    const QByteArray value = editor->modelValue();
    const int lineCount = 1 + static_cast<int>(std::count(value.cbegin(), value.cend(), '\n'));

    int line = 0;
    int column = 1;

    // 前缀 ":" 已被 quick access 吃掉，故 "::<offset>" 到这里的形态是 ":<offset>"
    // （对位基准：provider 收到的 value 同样只剩第二个冒号起）。
    if (input.startsWith(QLatin1Char(':')))
    {
        bool ok = false;
        qlonglong offset = input.mid(1).trimmed().toLongLong(&ok);
        if (!ok)
            return items;
        if (offset < 0)
            offset = static_cast<qlonglong>(value.size()) + offset;
        if (offset < 0 || offset > static_cast<qlonglong>(value.size()))
            return items;
        // 偏移 → 行列（对位 PositionAt：只认 '\n'，与基准 ITextModel 换行口径一致）。
        int cursorLine = 1;
        int cursorColumn = 1;
        for (qlonglong index = 0; index < offset; ++index)
        {
            if (value.at(static_cast<int>(index)) == '\n')
            {
                ++cursorLine;
                cursorColumn = 1;
            }
            else
            {
                ++cursorColumn;
            }
        }
        line = cursorLine;
        column = cursorColumn;
    }
    else
    {
        // 对位基准 `value.split(/,|:|#/)`：三处分隔符等价。
        const QStringList parts = input.split(QRegularExpression(QStringLiteral("[,:#]")));
        bool ok = false;
        line = parts.value(0).trimmed().toInt(&ok);
        if (!ok || line == 0)
            return items;
        if (line < 0)
            line = lineCount + 1 + line; // 负行号从末行倒推
        if (line < 1 || line > lineCount)
            return items;

        if (parts.size() > 1)
        {
            const QString columnText = parts.at(1).trimmed();
            if (!columnText.isEmpty())
            {
                bool columnOk = false;
                int requested = columnText.toInt(&columnOk);
                if (!columnOk || requested == 0)
                    return items;
                if (requested < 0)
                {
                    // 负列从行尾倒推（对位 parsePosition 的 lineMaxColumn 分支）。
                    requested = lineLength(value, line) + 1 + requested;
                }
                if (requested < 1)
                    return items;
                column = requested;
            }
        }
    }

    quickinput::IQuickPickItem item;
    item.id = QStringLiteral("goto.line.%1,%2").arg(line).arg(column);
    item.label = column > 1 ? QStringLiteral("转到第 %1 行，第 %2 列").arg(line).arg(column)
                            : QStringLiteral("转到第 %1 行").arg(line);
    item.description = QStringLiteral("转到行");
    item.detail = QStringLiteral("%1 %2").arg(line).arg(column);
    // 对位基准 GotoLineQuickPickItem 的 alwaysShow：解析结果唯一，不参与模糊过滤。
    item.alwaysShow = true;
    items.push_back(item);
    return items;
}

std::vector<quickinput::IQuickPickItem> Workbench::buildSymbolItems(const QString &query) const
{
    Q_UNUSED(query); // 这里只产出候选全集；按查询串的过滤与排序在 provider 注册闭包里做完。
    std::vector<quickinput::IQuickPickItem> items;
    // 对位 GotoSymbolQuickAccessProvider（editor/contrib/quickAccess/browser/
    // gotoSymbolQuickAccess.ts）：符号唯一来源是 IOutlineModelService.getOrCreate(model)，
    // 壳不解析任何语言语法——provider 归语言层（ps_language_service 的
    // documentSymbols.h 的 registerBuiltinDocumentSymbolProviders），与 ILanguageService 同一条线。
    ICodeEditor *editor = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr;
    if (!editor || !editor->hasModel())
        return items;

    editor::OutlineTarget target;
    target.uri = editor->modelUri();
    target.languageId = editor->languageId();
    target.source = editor->modelValue();
    editor::OutlineModel *model = m_outlineModelService.getOrCreate(target);
    if (model == nullptr)
        return items;

    for (const editor::DocumentSymbol &symbol : model->asFlatList())
    {
        quickinput::IQuickPickItem item;
        // id 编码行号与列：同一文件里允许重名符号（重载/同名嵌套），行列保证候选唯一，
        // 也让 accept 时不必再回查符号表（C++ 无泛型 item 承载位置）。
        item.id = QStringLiteral("symbol.%1,%2")
                      .arg(symbol.selectionRange.startLineNumber)
                      .arg(symbol.selectionRange.startColumn);
        item.label = symbol.name;
        item.description = editor::symbolKindLabel(symbol.kind);
        item.detail = symbol.detail;
        items.push_back(item);
    }
    return items;
}

std::vector<quickinput::IQuickPickItem> Workbench::buildWorkspaceSymbolItems(const QString &query) const
{
    Q_UNUSED(query); // 这里只产出候选全集；按查询串的过滤与排序在 provider 注册闭包里做完。
    std::vector<quickinput::IQuickPickItem> items;
    const QString root = workspaceFolder();
    if (root.isEmpty() || !QDir(root).exists())
        return items;

    // 对位 VSCode SymbolsQuickAccessProvider（symbolsQuickAccess.ts:91 _getPicks）：
    // 遍历工作区文件，逐个经 IOutlineModelService 取符号（符号解析归语言层，壳不认语法）。
    // 与 "@"（buildSymbolItems，仅活动编辑器）的区别是扫描范围：此处扫整个 workspace。
    ILanguageService *languages = m_services ? m_services->accessor().get(Extensions::LanguageService) : nullptr;

    ISearchQuery searchQuery;
    searchQuery.type = QueryType::File;
    searchQuery.folderQueries << root;
    searchQuery.maxResults = 300; // 符号需逐文件读盘+解析，上限比文件搜索更保守。
    const ISearchComplete complete = SearchService::instance().fileSearch(searchQuery);
    for (const ISearchResult &result : complete.results)
    {
        const QString path = result.resource;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QByteArray bytes = file.read(kWorkspaceSymbolMaxBytes);
        file.close();
        const QString source = QString::fromUtf8(bytes);
        const QString firstLine = source.section(QLatin1Char('\n'), 0, 0);
        const QString languageId = languages ? languages->guessLanguageIdByFilepathOrFirstLine(path, firstLine)
                                             : QString::fromLatin1(kPlaintextLanguageId);

        editor::OutlineTarget target;
        target.uri = path;
        target.languageId = languageId;
        target.source = bytes;
        editor::OutlineModel *model = m_outlineModelService.getOrCreate(target);
        if (!model)
            continue;

        const QString relative = result.previewText.isEmpty() ? QFileInfo(path).fileName() : result.previewText;
        for (const editor::DocumentSymbol &symbol : model->asFlatList())
        {
            quickinput::IQuickPickItem item;
            // id 编码「行列 | 文件路径」：accept 时据此打开文件并 reveal 到符号行
            // （基准 openSymbol → editorService.openEditor + revealRange）。
            item.id = QStringLiteral("wsymbol.%1,%2|%3")
                          .arg(symbol.selectionRange.startLineNumber)
                          .arg(symbol.selectionRange.startColumn)
                          .arg(path);
            item.label = symbol.name;
            item.description = editor::symbolKindLabel(symbol.kind);
            item.detail = relative + (symbol.detail.isEmpty() ? QString() : QStringLiteral(" ") + symbol.detail);
            items.push_back(item);
        }
    }
    return items;
}

bool Workbench::saveDirtyEditorForAutoSave()
{
    // 对位 files.autoSave 的保存动作：取活动组的活动输入，dirty 且已落盘（非 untitled）才存。
    // untitled 需弹另存对话框，与后台自动保存语义冲突，跳过（形态差异，如实登记）。
    if (!m_parts.editor || !m_editorService)
        return false;
    EditorGroupModel *model = m_parts.editor->groupModel(m_parts.editor->activeGroupIndex());
    const EditorInputPtr input = model ? model->activeEditor() : EditorInputPtr();
    if (!input || !input->isDirty())
        return false;
    if (hasCapability(input->capabilities(), EditorInputCapabilities::Untitled))
        return false;
    const bool ok = m_editorService->save(input);
    if (ok)
        SearchService::instance().clearCache(); // 与手动保存同一后置（保存后搜索缓存失效）。
    return ok;
}

void Workbench::openEditorForPath(const QString &path)
{
    const QFileInfo fileInfo(path);
    if (!fileInfo.isFile() || !m_editorService)
        return;
    const IResourceEditorInput ref{fileInfo.absoluteFilePath(),
                                   QMimeDatabase().mimeTypeForFile(fileInfo, QMimeDatabase::MatchDefault).name(),
                                   fileInfo.fileName()};
    // 文件由 Scintilla（priority=Default, scheme=file）唯一承载，不再有 builtin 文本编辑器兜底分支。
    const QString viewType = m_editorService->editorViewTypeFor(ref);
    if (!viewType.isEmpty())
        m_editorService->openEditor(viewType, ref);
}

std::vector<quickinput::IQuickPickItem> Workbench::buildFileItems(const QString &query) const
{
    Q_UNUSED(query); // 这里只产出候选全集；按查询串的过滤与排序在 provider 注册闭包里做完。
    std::vector<quickinput::IQuickPickItem> items;
    const QString root = workspaceFolder();
    if (root.isEmpty() || !QDir(root).exists())
        return items;

    // 对位基准：文件候选经 ISearchService.fileSearch 提供。
    // 上限防止超大工作区遍历拖垮面板；排除规则在 SearchService 内对位 search.exclude。
    ISearchQuery searchQuery;
    searchQuery.type = QueryType::File;
    searchQuery.folderQueries << root;
    searchQuery.maxResults = 500;
    const ISearchComplete complete = SearchService::instance().fileSearch(searchQuery);
    for (const ISearchResult &result : complete.results)
    {
        const QString path = result.resource;
        const QString relative = result.previewText;
        quickinput::IQuickPickItem item;
        // id 编码绝对路径：accept 时据此走 editorService 打开（基准文件 provider 的 item 带 resource）。
        item.id = QStringLiteral("file|%1").arg(QFileInfo(path).absoluteFilePath());
        item.label = QFileInfo(path).fileName();
        item.description = QStringLiteral("文件");
        item.detail = relative;
        items.push_back(item);
    }
    return items;
}

std::vector<quickinput::IQuickPickItem> Workbench::buildTextSearchItems(const QString &query) const
{
    std::vector<quickinput::IQuickPickItem> items;
    if (query.trimmed().isEmpty())
        return items;
    const QString root = workspaceFolder();
    if (root.isEmpty() || !QDir(root).exists())
        return items;

    // 对位基准 workbench.action.findInFiles → ISearchService.textSearch（骨架转正的真实消费者）：
    // 在工作区逐行正则匹配 query，命中项带行号，点击跳到命中文件/行。
    ISearchQuery searchQuery;
    searchQuery.type = QueryType::Text;
    searchQuery.folderQueries << root;
    searchQuery.contentPattern.pattern = query;
    searchQuery.contentPattern.isRegExp = false;
    searchQuery.maxResults = 200;
    const ISearchComplete complete = SearchService::instance().textSearch(searchQuery);
    for (const ISearchResult &result : complete.results)
    {
        const QString path = result.resource;
        const QString preview = result.previewText.trimmed();
        quickinput::IQuickPickItem item;
        // id 编码「行号 | 绝对路径」：accept 时据此打开命中文件（基准 textSearch 结果项带 resource）。
        item.id = QStringLiteral("text.%1|%2").arg(result.lineNumber).arg(QFileInfo(path).absoluteFilePath());
        item.label = preview.isEmpty() ? QFileInfo(path).fileName()
                                       : QStringLiteral("%1:%2").arg(QFileInfo(path).fileName()).arg(result.lineNumber);
        item.description = QStringLiteral("文本搜索");
        item.detail = preview + QLatin1Char(' ') + path;
        items.push_back(item);
    }
    return items;
}

bool Workbench::activateQuickAccessItem(const quickinput::IQuickPickItem &item)
{
    // 对位基准各 provider 的 accept 派发：基准 item 是泛型 IQuickPick<T> 下的子类型
    // （ICommandPickItem / IFileQuickPickItem …），C++ 侧 IQuickPickItem 非泛型，
    // payload 编码进 id，这里按 id 前缀落位（语言差异，见 minimal/AGENTS.md 语言差异条目）。
    const QString &id = item.id;

    if (id.startsWith(QStringLiteral("quick.editor.")))
    {
        bool ok = false;
        const int index = id.mid(QStringLiteral("quick.editor.").size()).toInt(&ok);
        if (ok && m_parts.editor)
            m_parts.editor->activateIndex(index);
        return ok;
    }

    if (id.startsWith(QStringLiteral("quick.panel.")))
    {
        // quick.panel.<regionKey>.<index>：regionKey 反查回 ViewContainerLocation 取面板控件。
        const QString rest = id.mid(QStringLiteral("quick.panel.").size());
        const int dot = rest.lastIndexOf(QLatin1Char('.'));
        if (dot <= 0)
            return false;
        const QString regionKey = rest.left(dot);
        bool ok = false;
        const int index = rest.mid(dot + 1).toInt(&ok);
        if (!ok)
            return false;
        const nextpilot::plotscope::workbench::ViewContainerLocation locations[] = {
            nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar,
            nextpilot::plotscope::workbench::ViewContainerLocation::AuxiliaryBar,
            nextpilot::plotscope::workbench::ViewContainerLocation::Panel,
        };
        for (const auto location : locations)
        {
            if (viewContainerLocationName(location) != regionKey)
                continue;
            const QList<QWidget *> panels = m_parts.panel->panelWidgets(location);
            if (index >= 0 && index < panels.size() && m_layout)
                m_layout->focusPanel(panels.at(index));
            return true;
        }
        return false;
    }

    if (id.startsWith(QStringLiteral("quick.activity.")))
    {
        const QString activityId = id.mid(QStringLiteral("quick.activity.").size());
        if (activityId.isEmpty())
            return false;
        m_parts.activitybar->activate(activityId, ActivitybarPart::RibbonSync::Yes);
        return true;
    }

    if (id.startsWith(QStringLiteral("goto.line.")))
    {
        // goto.line.<line>,<column>：执行时再取活动编辑器，候选展示到回车之间换页签也不失效。
        const QStringList parts = id.mid(QStringLiteral("goto.line.").size()).split(QLatin1Char(','));
        bool okLine = false;
        bool okColumn = false;
        const int line = parts.value(0).toInt(&okLine);
        const int column = parts.value(1).toInt(&okColumn);
        if (!okLine || !okColumn)
            return false;
        if (ICodeEditor *target = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr)
            target->revealPosition(line, column);
        return true;
    }

    if (id.startsWith(QStringLiteral("symbol.")))
    {
        // symbol.<line>,<column>：活动编辑器内符号。
        const QStringList parts = id.mid(QStringLiteral("symbol.").size()).split(QLatin1Char(','));
        bool okLine = false;
        bool okColumn = false;
        const int line = parts.value(0).toInt(&okLine);
        const int column = parts.value(1).toInt(&okColumn);
        if (!okLine || !okColumn)
            return false;
        if (ICodeEditor *target = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr)
            target->revealPosition(line, column);
        return true;
    }

    if (id.startsWith(QStringLiteral("wsymbol.")))
    {
        // wsymbol.<line>,<column>|<path>：工作区符号——打开文件后 reveal 到符号行列。
        const QString payload = id.mid(QStringLiteral("wsymbol.").size());
        const int bar = payload.indexOf(QLatin1Char('|'));
        if (bar <= 0)
            return false;
        const QStringList parts = payload.left(bar).split(QLatin1Char(','));
        bool okLine = false;
        bool okColumn = false;
        const int line = parts.value(0).toInt(&okLine);
        const int column = parts.value(1).toInt(&okColumn);
        if (!okLine || !okColumn)
            return false;
        openEditorForPath(payload.mid(bar + 1));
        if (ICodeEditor *target = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr)
            target->revealPosition(line, column);
        return true;
    }

    if (id.startsWith(QStringLiteral("file|")))
    {
        openEditorForPath(id.mid(QStringLiteral("file|").size()));
        return true;
    }

    if (id.startsWith(QStringLiteral("text.")))
    {
        // text.<line>|<path>：全文搜索命中项——打开文件并 reveal 到命中行。
        const QString payload = id.mid(QStringLiteral("text.").size());
        const int bar = payload.indexOf(QLatin1Char('|'));
        if (bar <= 0)
            return false;
        bool okLine = false;
        const int line = payload.left(bar).toInt(&okLine);
        openEditorForPath(payload.mid(bar + 1));
        if (okLine)
            if (ICodeEditor *target = m_parts.editor ? m_parts.editor->getActiveCodeEditor() : nullptr)
                target->revealPosition(line, 1);
        return true;
    }

    return false;
}

void Workbench::showCommandPalette()
{
    updateCommandContext();
    // 对位 VSCode Ctrl+Shift+P：预填 ">" 进入命令 provider；删掉前缀回 default。
    if (auto *quickInput = m_services ? m_services->accessor().get(quickinput::Extensions::QuickInputService) : nullptr)
        quickInput->quickAccess().show(QStringLiteral(">"), quickinput::IQuickAccessOptions{});
}

void Workbench::showQuickSwitch()
{
    updateCommandContext();
    // 对位 VSCode Ctrl+P：default provider（编辑器/面板/Activity 快速切换 + 文件候选）。
    if (auto *quickInput = m_services ? m_services->accessor().get(quickinput::Extensions::QuickInputService) : nullptr)
        quickInput->quickAccess().show(QString(), quickinput::IQuickAccessOptions{});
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
        const CommandPresentation *meta = m_commands->getCommandPresentation(id);
        if (meta && !meta->when.isEmpty() &&
            !commands::contextKeyService().whenExpr(meta->when).evaluate(commands::contextKeyService()))
            reason = QStringLiteral("命令当前不可用: %1").arg(meta->when);
        // 能否执行看 enablement（enabledState），disabledReason 只用来解释原因：
        // 对位基准 command.enablement 决定 canExecute，reason 只是文案。
        if (reason.isEmpty() && meta && meta->enabledState && !meta->enabledState())
            reason = meta->disabledReason ? meta->disabledReason() : QStringLiteral("命令当前不可用");
    }
    const bool ok = reason.isEmpty() && m_commands->execute(id, &reason);
    if (!ok && error)
        *error = reason;
    if (!ok && !reason.isEmpty())
        m_parts.statusbar->showMessage(reason);
    // 执行后按真实状态重算按钮态（勾选态/可用态）。画布交互（缩放平移）也会改视图状态，
    // 因此焦点变化时同样重算，见 initWorkbench 里的 focusChanged 订阅。
    updateCommandContext();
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
        // 水印条目上的键位文本源自键位表：改键后必须重灌，否则水印继续显示旧键位
        // （基准 EditorGroupWatermark 订阅 keybindingService.onDidUpdateKeybindings 重渲染）。
        applyEditorWatermark();
    });
    dialog->exec();
}

void Workbench::applyKeybindingConfig()
{
    if (!m_keybindings || !m_commandService)
        return;
    const QVariant raw = configuration().scopedValue(ConfigurationScope::Window, QStringLiteral("ui.keybindings"));
    QJsonObject object = QJsonDocument::fromJson(raw.toString().toUtf8()).object();
    QHash<QString, QString> overrides;
    // 旧命令 id 迁移：file.saveLayout → layout.save；file.importLayout / layout.import → layout.restore。
    // 阶段3：view.toggle* → VSCode Action2 id，让用户旧配置里的自定义键位平滑迁到新命令。
    // 旧配置里的键位映射到新 id；新 id 同时存在时以新 id 为准。
    static const QHash<QString, QString> kLegacyCommandIds = {
        {QStringLiteral("file.saveLayout"), QStringLiteral("layout.save")},
        {QStringLiteral("file.importLayout"), QStringLiteral("layout.restore")},
        {QStringLiteral("layout.import"), QStringLiteral("layout.restore")},
        {QStringLiteral("view.toggleSideBar"), QStringLiteral("workbench.action.toggleSidebarVisibility")},
        {QStringLiteral("view.toggleAuxZone"), QStringLiteral("workbench.action.toggleAuxiliaryBar")},
        {QStringLiteral("view.togglePanel"), QStringLiteral("workbench.action.togglePanel")},
        // 轮2：自造命令 id 回归基准原名，旧配置里的自定义键位平滑迁移到新 id。
        {QStringLiteral("palette.show"), QStringLiteral("workbench.action.showCommands")},
        {QStringLiteral("quick.switch"), QStringLiteral("workbench.action.quickOpen")},
        {QStringLiteral("editor.next"), QStringLiteral("workbench.action.nextEditor")},
        {QStringLiteral("editor.close"), QStringLiteral("workbench.action.closeActiveEditor")},
        {QStringLiteral("editor.split"), QStringLiteral("workbench.action.splitEditor")},
        {QStringLiteral("preferences.keybindings"), QStringLiteral("workbench.action.openGlobalKeybindings")},
        {QStringLiteral("help.about"), QStringLiteral("workbench.action.showAboutDialog")},
        {QStringLiteral("preferences.open"), QStringLiteral("workbench.action.openSettings")},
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
    configuration().setScopedValue(ConfigurationScope::Window, QStringLiteral("ui.keybindings"),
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
        if (!m_commands->hasHandler(id))
            continue;
        const QString sequence = m_keybindings->sequenceFor(id);
        if (sequence.isEmpty() || KeybindingsRegistry::isChord(sequence))
            continue;
        // Ctrl+Tab / Ctrl+W 在脚本编辑器内有面板级快捷键，交给 eventFilter 分流。
        if (id == QStringLiteral("workbench.action.nextEditor") ||
            id == QStringLiteral("workbench.action.closeActiveEditor"))
            continue;
        // 全局快捷键载体不是动作栏视图项（基准 keybindings 不走 ActionBar），直接建 QAction，
        // 由 Workbench 父子树持有，避免把它误登记进 ActionBar 账本。
        // primary + secondary 并列注册（对位基准 keybinding.secondary，如 showCommands 的 F1）。
        auto installShortcut = [this, &used, id](const QString &seq) {
            if (seq.isEmpty() || KeybindingsRegistry::isChord(seq))
                return;
            if (used.contains(seq))
                return; // 冲突的绑定不注册；Palette 会标“(冲突)”
            used.insert(seq);
            auto *action = new QAction(this);
            action->setObjectName(QStringLiteral("command.action.%1").arg(id));
            action->setShortcut(QKeySequence(seq));
            action->setShortcutContext(Qt::WindowShortcut);
            addAction(action);
            // 对位基准 AbstractKeybindingService._doDispatch：分派前按 when 求值。
            // 通用 QAction 快捷键按 when 求值分派。when 依赖运行时上下文，触发时求值：
            // 不满足则拒绝分派（基准 keybindingResolver 的 when 为 false 即不 resolve）。
            connect(action, &QAction::triggered, this, [this, id]() {
                if (!evaluateWhen(m_keybindings->whenFor(id)))
                    return;
                (void)executeCommand(id);
            });
            m_keybindingActions.append(action);
        };
        installShortcut(sequence);
        for (const QString &secondary : m_keybindings->secondariesFor(id))
            installShortcut(secondary);
    }
}

#ifdef Q_OS_LINUX
// Linux 拖拽贴边分屏：按下点是否属于标题栏可拖区（排除交互控件，口径见
// titlebarPart.h 的 hitTitleBarDragRegion 头注）。返回 true 时事件被吞、交给 startSystemMove。
bool Workbench::isTitleBarDragTarget(const QPoint &globalPos) const
{
    const QWidget *candidates[] = {
        windowButtonBar(),
        ribbonBar() ? static_cast<const QWidget *>(ribbonBar()->quickAccessBar()) : nullptr,
        ribbonBar() ? static_cast<const QWidget *>(ribbonBar()->rightButtonGroup()) : nullptr,
        ribbonBar() ? static_cast<const QWidget *>(ribbonBar()->applicationButton()) : nullptr,
        ribbonBar() ? static_cast<const QWidget *>(ribbonBar()->titleIconWidget()) : nullptr,
        ribbonBar() ? static_cast<const QWidget *>(ribbonBar()->ribbonTabBar()) : nullptr,
    };
    QList<QRect> excluded;
    for (const QWidget *w : candidates)
    {
        if (w && w->isVisible())
            excluded.append(QRect(mapFromGlobal(w->mapToGlobal(QPoint(0, 0))), w->rect().size()));
    }
    const int titleHeight = ribbonBar() ? ribbonBar()->titleBarHeight() : 0;
    return nextpilot::plotscope::workbench::hitTitleBarDragRegion(mapFromGlobal(globalPos), rect(), titleHeight,
                                                                  excluded, isFullScreen());
}
#endif

bool Workbench::eventFilter(QObject *watched, QEvent *event)
{
    // 无边框窗口边缘 resize 转发。SAFramelessHelper 的 filter 只装在 mainWindow，
    // 落在状态栏/ADS dock/系统按钮栏等子控件上的边缘鼠标事件被吞、到不了框架 resize 状态机。
    // 这里在 qApp 级 filter 把命中窗口外缘（屏幕坐标口径，同 WM_NCHITTEST）的按键序列转发回
    // mainWindow（正如 SARibbon 为 ribbon 所做的那样）。纯 Qt、跨平台，不动 vendored SARibbon。
    //
    // borderWidth=5 与 SAFramelessHelper 默认一致：转发后框架用自己的 5px 再算具体边，
    // 命中带口径必须相同，否则多转发的像素框架不认、反而干扰子控件正常点击。
    {
        const auto et = event->type();
        const bool isMouseSequence =
            et == QEvent::MouseButtonPress || et == QEvent::MouseMove || et == QEvent::MouseButtonRelease;
        // watched == this 的是我们 sendEvent 转发进来的事件，直接放行避免递归。
        if (isMouseSequence && watched != this)
        {
            auto *me = static_cast<QMouseEvent *>(event);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
            const QPoint screenPos = me->globalPos();
#else
            const QPoint screenPos = me->globalPosition().toPoint();
#endif
            const QRect frame = frameGeometry(); // 外缘矩形，与 screenPos 同域（屏幕坐标）
            constexpr int kResizeBorder = 5;
            using nextpilot::plotscope::workbench::hitTestResizeBorder;
            using nextpilot::plotscope::workbench::ResizeEdge;
            const ResizeEdge edge =
                hitTestResizeBorder(screenPos, frame, kResizeBorder, isMaximized() || isFullScreen());
            const bool onBorder = edge != ResizeEdge::None;

            if (onBorder && et == QEvent::MouseButtonPress && me->button() == Qt::LeftButton)
                m_resizeForwarding = true;

            if (m_resizeForwarding)
            {
                if (et == QEvent::MouseButtonRelease)
                    m_resizeForwarding = false;
                // 交回主窗口，让 SAFramelessHelper 既有的 resize 状态机接管；吞掉原事件，
                // 避免边缘点击同时触发子控件自身行为（如状态栏项点击）。
                QApplication::sendEvent(this, event);
                return true;
            }
        }
    }

#ifdef Q_OS_LINUX
    // Linux 拖拽贴边分屏：标题栏左键按下切 QWindow::startSystemMove() 把拖动还给
    // WM——Mutter/KWin 的贴边半屏预览/四角分屏只对 WM 接管的拖动生效，SAFramelessHelper
    // 的 QWidget::move() 模拟拖拽 WM 看不见。命中判定与排除控件清单口径同 saribbon
    // Windows nativeEvent 的 HTCAPTION（纯函数 hitTitleBarDragRegion，可单测）。
    // 系统接管成功则吞掉 press；失败（offscreen 等无 WM 的平台）不吞，模拟拖拽兜底。
    if (event->type() == QEvent::MouseButtonPress && watched != this)
    {
        auto *me = static_cast<QMouseEvent *>(event);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
        const QPoint globalPos = me->globalPos();
#else
        const QPoint globalPos = me->globalPosition().toPoint();
#endif
        if (me->button() == Qt::LeftButton && isTitleBarDragTarget(globalPos))
        {
            const QPoint local = mapFromGlobal(globalPos);
            // 双击最大化/还原：系统接管后 Qt 收不到 DblClick，这里自己判定
            // （间隔与位置口径同 Qt：doubleClickInterval + 4px 拖拽启动距离）。
            if (m_titlePressValid && m_titlePressTimer.elapsed() <= QApplication::doubleClickInterval() &&
                qAbs(local.x() - m_titlePressPos.x()) <= 4 && qAbs(local.y() - m_titlePressPos.y()) <= 4)
            {
                m_titlePressValid = false;
                // frameless 窗口 flags 没有 WindowMaximizeButtonHint（KWin/Xvfb 探针实测
                // hasMaxHint=0），不能拿它当双击开关——否则双击最大化永远不触发。
                // 全屏已在 hitTitleBarDragRegion 排除，命中即标题栏，双击直接切换。
                if (isMaximized())
                    showNormal();
                else
                    showMaximized();
                return true;
            }
            m_titlePressTimer.restart();
            m_titlePressPos = local;
            m_titlePressValid = true;

            if (QWindow *w = windowHandle(); w && w->startSystemMove())
                return true;
            // startSystemMove 失败：落入下方既有流程，SAFramelessHelper 模拟拖拽兜底。
        }
    }
#endif

    // files.autoSave onWindowChange（F13）：窗口失活时保存。
    if (event->type() == QEvent::ApplicationDeactivate && m_autoSave)
        m_autoSave->onWindowDeactivated();
    if ((event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride) || !m_keybindings)
        return SARibbonMainWindow::eventFilter(watched, event);

    auto *key = static_cast<QKeyEvent *>(event);
    const QString sequence = QKeySequence(key->keyCombination()).toString(QKeySequence::PortableText);
    if (sequence.isEmpty())
        return SARibbonMainWindow::eventFilter(watched, event);

    // 快捷键分流只按 keybinding 的 when 求值，不看控件类名。
    updateEditorMultiTabContext();
    const QString editorNextSequence = m_keybindings->sequenceFor(QStringLiteral("workbench.action.nextEditor"));
    const QString editorCloseSequence =
        m_keybindings->sequenceFor(QStringLiteral("workbench.action.closeActiveEditor"));
    if (editorNextSequence.isEmpty() && editorCloseSequence.isEmpty())
        return SARibbonMainWindow::eventFilter(watched, event);
    if (!m_parts.editor)
        return SARibbonMainWindow::eventFilter(watched, event);
    const bool editorNextAllowed = evaluateWhen(m_keybindings->whenFor(QStringLiteral("workbench.action.nextEditor")));
    const bool editorCloseAllowed =
        evaluateWhen(m_keybindings->whenFor(QStringLiteral("workbench.action.closeActiveEditor")));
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
        const QString id = isEditorNext ? QStringLiteral("workbench.action.nextEditor")
                                        : QStringLiteral("workbench.action.closeActiveEditor");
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
        if (m_commands->hasHandler(id))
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
        if (steps.size() == 2 && steps.at(0) == sequence && m_commands->hasHandler(it.key()))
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

// 无边框窗口 1px 外沿描边：基准 layout.ts updateWindowBorder 的 Qt 等效层。
// 本仓 Qt frameless 没有 DWM/原生窗口描边，浅色主题下整窗白色与桌面背景融合；
// 布局已在构造时 contentsMargins 内缩 1px，这里沿外沿画 1px 线即可露出不被子件盖住。
// 取色判定（fullscreen 排除 / 激活-失焦两 token / inactive 缺省回退 active）在
// layout.h 纯函数，配单测；颜色本体 token 登记在 miscColors.cpp。
void Workbench::paintEvent(QPaintEvent *event)
{
    SARibbonMainWindow::paintEvent(event);
    using nextpilot::plotscope::workbench::windowBorderColor;
    const std::optional<QColor> border = windowBorderColor(
        isFullScreen(), isActiveWindow(), WorkbenchThemeService::themeColor(QStringLiteral("window.activeBorder")),
        WorkbenchThemeService::themeColor(QStringLiteral("window.inactiveBorder")));
    if (!border)
        return;
    QPainter painter(this);
    painter.setPen(*border); // 1 逻辑像素，对位基准 CSS `border: 1px solid`
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
}

// 激活/失焦切换时重绘：描边色在 active/inactive 两 token 间切换（基准
// activeContainer class 切换），不重绘就会停留在旧色上。
void Workbench::changeEvent(QEvent *event)
{
    SARibbonMainWindow::changeEvent(event);
    if (event->type() == QEvent::ActivationChange)
        update();
}

storage::IStorageService *Workbench::storage() const
{
    return m_services ? m_services->accessor().get(Extensions::StorageService) : nullptr;
}

namespace {
// 运行态键名（每个名字都在基准或豁免表里有出处，先补表再用）：
//   - `windowsState`：对位基准 windowsStateHandler.ts:72 的 `windowsState`（APPLICATION scope）
//   - `layout.dockVersion` / `layout.adsLayout`：「无 VSCode 对位」，由 Layout 持有（ADS 豁免控件）
//   - `titlebar.ribbonPage`：「无 VSCode 对位」，由 RibbonPart（对位 TitlebarPart）持有
// `workbench.` 前缀在基准里专属于 LayoutStateModel.STORAGE_PREFIX，本仓没有对应部件键，故不使用。
const QString kWindowStateKey = QStringLiteral("windowsState");
const QString kDockVersionKey = QStringLiteral("layout.dockVersion");
const QString kAdsLayoutKey = QStringLiteral("layout.adsLayout");
const QString kRibbonPageKey = QStringLiteral("titlebar.ribbonPage");
} // namespace

void Workbench::saveState()
{
    if (!m_commandService)
        return;
    if (auto *state = storage())
    {
        // 键与作用域对位基准：窗口态/UI 状态在基准是应用级（官方 PROFILE，本仓单 profile 落
        // Application）；布局状态（layout.ts 的 LayoutStateKeys）属 Workspace。
        state->store(kWindowStateKey, captureWindowState(), StorageScope::Application);
        const QJsonObject layout = captureWorkbenchLayout();
        state->store(kDockVersionKey, layout.value(QStringLiteral("layoutVersion")), StorageScope::Workspace);
        state->store(kAdsLayoutKey, layout.value(QStringLiteral("adsLayout")), StorageScope::Workspace);
        state->store(kRibbonPageKey, ribbonPage(), StorageScope::Workspace);
        // 页签清单（对位基准 editorpart.state，Workspace 作用域）：保存当前打开的
        // (viewType, resource, mime)，重启后按档位重建。read 侧见 restoreEditors。
        if (m_editorService)
        {
            QJsonArray editors;
            for (const auto &opened : m_editorService->openedEditors())
            {
                QJsonObject entry;
                entry.insert(QStringLiteral("viewType"), opened.viewType);
                entry.insert(QStringLiteral("resource"), opened.ref.resource);
                entry.insert(QStringLiteral("mime"), opened.ref.mime);
                editors.append(entry);
            }
            QJsonObject editorState;
            editorState.insert(QStringLiteral("editors"), editors);
            state->store(kEditorStateKey, editorState, StorageScope::Workspace);
        }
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
        const QJsonObject window = state->getObject(kWindowStateKey, StorageScope::Application);
        if (!window.isEmpty())
            applyWindowState(window);
        QJsonObject layout;
        const int layoutVersion = static_cast<int>(state->getNumber(kDockVersionKey, StorageScope::Workspace, 0.0));
        const QString adsLayout = state->get(kAdsLayoutKey, StorageScope::Workspace);
        if (layoutVersion > 0)
            layout.insert(QStringLiteral("layoutVersion"), layoutVersion);
        if (!adsLayout.isEmpty())
            layout.insert(QStringLiteral("adsLayout"), adsLayout);
        if (!layout.isEmpty())
            applyWorkbenchLayout(layout);
        // ribbon 页签：构造期页签栏尚未就位，只登记；首次 showEvent 再切。
        const int page = static_cast<int>(state->getNumber(kRibbonPageKey, StorageScope::Workspace, -1.0));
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
    return !state->getObject(kWindowStateKey, StorageScope::Application).isEmpty() ||
           !state->get(kAdsLayoutKey, StorageScope::Workspace).isEmpty() ||
           !state->getObject(kEditorStateKey, StorageScope::Workspace).isEmpty() ||
           state->getNumber(kRibbonPageKey, StorageScope::Workspace, -1.0) >= 0;
}

void Workbench::migrateLegacyWindowState(storage::IStorageService *storage)
{
    const QJsonObject legacy = configuration().json(ConfigurationScope::Window, QStringLiteral("window/state"));
    if (legacy.isEmpty())
        return;
    const bool empty = storage->getObject(kWindowStateKey, StorageScope::Application).isEmpty() &&
                       storage->get(kAdsLayoutKey, StorageScope::Workspace).isEmpty();
    if (empty)
    {
        // 拆到各自的键与作用域（窗口态 → Application；ADS 布局/ribbon 页签 → Workspace）。
        QJsonObject window;
        QString adsLayout;
        int layoutVersion = 0;
        int ribbonPageValue = -1;
        for (auto it = legacy.begin(); it != legacy.end(); ++it)
        {
            const QString key = it.key();
            if (key == QStringLiteral("windowGeometry") || key == QStringLiteral("windowState"))
                window.insert(key, it.value());
            else if (key == QStringLiteral("layoutVersion"))
                layoutVersion = it.value().toInt(0);
            else if (key == QStringLiteral("adsLayout"))
                adsLayout = it.value().toString();
            else if (key == QStringLiteral("ribbonPage"))
                ribbonPageValue = it.value().toInt(-1);
        }
        storage->store(kWindowStateKey, window, StorageScope::Application);
        if (layoutVersion > 0)
            storage->store(kDockVersionKey, layoutVersion, StorageScope::Workspace);
        if (!adsLayout.isEmpty())
            storage->store(kAdsLayoutKey, adsLayout, StorageScope::Workspace);
        if (ribbonPageValue >= 0)
            storage->store(kRibbonPageKey, ribbonPageValue, StorageScope::Workspace);
        storage->flush();
    }
    // 删键而不是写空对象：写 {} 会让 settings.json 留一条残键，"同一键禁止两头写"名不副实。
    configuration().removeScoped(ConfigurationScope::Window, QStringLiteral("window/state"));
}

void Workbench::warnStorageMissing() const
{
    if (m_storageWarned)
        return;
    m_storageWarned = true;
    qWarning().noquote() << "[workbench] storage 服务不可用，窗口状态不会落盘/恢复（装配顺序需排查）";
}

namespace {
// 停靠布局版本：
//   4 = 左栏改为单一 ps.dock.sidebar；
//   5 = 修复"编辑器 tab 被塞进底部面板组"的坏快照——历史 v4 快照可能含错乱
//       布局，bump 让它们全部失效、自愈到默认正确布局（见 isDockLayoutHealthy）。
constexpr int kDockLayoutVersion = 5;
} // namespace

void Workbench::ensureActivityShell()
{
    if (m_parts.activitybar->shellFrame() || !m_layout->dock())
        return;

    if (m_layout->dock() && centralWidget() == static_cast<QWidget *>(m_layout->dock()))
        takeCentralWidget();

    // ADS 构造时会把自身设为 QMainWindow 的 centralWidget。Activity Bar 要
    // 占据左侧全高，必须把 ADS 放进一个普通横向布局：ActivityBarCompositeBar | DockManager。
    // 状态栏仍由 QMainWindow 管，所以在状态栏之上、ribbon 之下的通栏布局。
    auto *shellFrame = new QWidget(this);
    shellFrame->setObjectName(QStringLiteral("ps.shellFrame"));
    m_parts.activitybar->setShellFrame(shellFrame);
    auto *row = new QHBoxLayout(shellFrame);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);

    auto *activityBar = new ActivityBarCompositeBar(shellFrame);
    m_parts.activitybar->attach(activityBar);
    activityBar->setVisible(m_parts.activitybar->barVisible());
    // 竖条底色由本部件自己持有（VSCode `activityBar.background`），换肤时重取一次。
    activityBar->setBackgroundColor(m_theme->color(QStringLiteral("activityBar.background")));
    QObject::connect(m_theme, &WorkbenchThemeService::themeChanged, activityBar, [this, activityBar]() {
        activityBar->setBackgroundColor(m_theme->color(QStringLiteral("activityBar.background")));
    });
    row->addWidget(activityBar, 0);
    row->addWidget(m_layout->dock(), 1);
    setCentralWidget(shellFrame);

    QObject::connect(activityBar, &ActivityBarCompositeBar::activityActivated, activityBar, [this](const QString &id) {
        m_parts.activitybar->activate(id, nextpilot::plotscope::workbench::ActivitybarPart::RibbonSync::Yes);
    });
    QObject::connect(activityBar, &ActivityBarCompositeBar::settingsRequested, activityBar, [this]() {
        (void)m_commandService->executeCommand(QStringLiteral("workbench.action.openSettings"), {});
    });
    QObject::connect(
        activityBar, &ActivityBarCompositeBar::dockDropped, activityBar,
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

bool Workbench::setDockPageVisible(const QString &pageKey, bool visible)
{
    // 打开左栏页签且不属于当前 Activity 时，先切 Activity（与用户点图标同口径）。
    if (visible && m_parts.sidebar->isLeftPage(pageKey))
    {
        const QString activity = m_parts.activitybar->activityForPanel(pageKey);
        if (!activity.isEmpty() && activity != m_parts.activitybar->activeActivity())
            m_parts.activitybar->activate(activity, nextpilot::plotscope::workbench::ActivitybarPart::RibbonSync::No);
    }
    return m_layout->setPageVisible(pageKey, visible);
}

void Workbench::addViewTitleAction(const QString &viewId, QAction *action)
{
    if (viewId.isEmpty() || !action)
        return;
    // 对位 VSCode `viewPane.menuActions.push()`：动作先记进 ViewPane 的账本，再由
    // TitleActionsProvider 在 addDock 时取用；dock 已建则立即重挂一次。
    if (m_parts.viewPane)
        m_parts.viewPane->addViewTitleAction(viewId, action);
    ads::CDockWidget *dock = m_layout ? m_layout->pageDock(viewId) : nullptr;
    if (!dock)
        return;
    QList<QAction *> actions = dock->titleBarActions();
    if (!actions.contains(action))
        actions.append(action);
    dock->setTitleBarActions(actions);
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
    // 只固化健康布局：历史坏快照曾把编辑器 tab 塞进底部面板组， saveState 后
    // 每次启动都被 restoreState 如实恢复，用户看到"编辑器在下半、上半空占位"。
    // 保存前拦一道，坏布局宁可不落盘（下次走默认正确布局），避免固化。
    if (m_layout->isDockLayoutHealthy())
        state.insert(QStringLiteral("adsLayout"), QString::fromLatin1(m_layout->saveState().toBase64()));
    return state;
}

int Workbench::ribbonPage() const
{
    // 读控件真实下标，不读缓存字段——用户点页签时没有回写缓存。
    return m_parts.ribbon->bar() ? m_parts.ribbon->bar()->currentIndex() : m_parts.ribbon->currentPage();
}

void Workbench::showWindow()
{
    // 首次启动（没有几何快照）整窗最大化；有快照就按上次恢复出来的几何正常显示。
    // 判断依据只有一处：applyWindowState 是否真的恢复过几何，入口不再自己猜。
    if (m_windowStateRestored)
        show();
    else
        showMaximized();
}

void Workbench::applyWindowState(const QJsonObject &state)
{
    // 恢复出来的客户区是否完整落在某块屏幕的可用区（含任务栏、含多屏拼接）。
    // 判客户区（geometry）而非外框（frameGeometry）：Windows 原生 frame 路径下外框含
    // WS_THICKFRAME 命中带（数像素、允许伸出屏幕边缘），按外框判会把贴满屏的合法
    // 几何误判为超区、每次启动都丢快照走最大化。右/底框线与刻度都是客户区内容，
    // 关注点不变。
    auto fitsAvailableScreen = [](const QRect &client) {
        if (!client.isValid() || client.isEmpty())
            return false;
        for (const QScreen *screen : QGuiApplication::screens())
        {
            if (screen->availableGeometry().contains(client))
                return true;
        }
        return false;
    };

    const QString geom = state.value(QStringLiteral("windowGeometry")).toString();
    if (!geom.isEmpty())
    {
        restoreGeometry(QByteArray::fromBase64(geom.toLatin1()));
        // 快照里的几何按 DIP 存，换台机器/换缩放比后可能与当前屏幕不符：客户区比可用
        // 区还大时，右侧框线与底部刻度会被屏幕边缘切掉（图例也算到窗外）。判据只取
        // "客户区是否完整落在某块屏幕可用区内"，不成立就丢弃这份几何，交回
        // showWindow() 走最大化。
        if (fitsAvailableScreen(geometry()))
            m_windowStateRestored = true;
        else
            qWarning().noquote() << "[workbench] 窗口几何超出当前屏幕可用区，已丢弃并走最大化";
    }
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
    {
        m_layout->restoreState(QByteArray::fromBase64(ads.toLatin1()));
        // 恢复后再验一次：坏快照已被还原出来（区域页签占了中央列、编辑器被挤成一条，
        // 或中央区整块丢了）。这里**不再回滚成第二份快照**——ADS 的 restoreState()
        // 会删掉并重建整棵 area 树，连恢复两次的分割器尺寸按像素解释，结果就是
        // "区域页签在中间、编辑器成缝"的畸形几何。改为打一个修复标记，等窗口拿到
        // 真实几何后按声明把区域页签归位（Layout::rehomeRegionDocks），并清掉磁盘
        // 上的坏副本，下一拍起就是对的。
        if (!m_layout->isDockLayoutHealthy())
        {
            m_layoutNeedsRepair = true;
            if (auto *storageService = storage())
            {
                storageService->remove(kAdsLayoutKey, StorageScope::Workspace);
                storageService->remove(kDockVersionKey, StorageScope::Workspace);
            }
            qWarning().noquote() << "[workbench] 检测到损坏的 ADS 布局快照，已丢弃并在显示后归位区域";
        }
        // 不论快照好坏都兜一道：中央编辑器区不可关闭，恢复后必须存在一个编辑器组
        // （坏快照会把中央 area 整块清掉，用户看到的就是"中央空了、再也回不来"）。
        // 先按活树把编辑器的组缓存重新绑回（restoreState 重建了整棵 area 树），
        // 再补占位；顺序反了会把刚补好的组又清空，或让 setContent 另建一条区域。
        m_parts.editor->reconcileAfterLayoutRestore();
        m_parts.editor->ensureCentralArea();
    }
}

void Workbench::appendMessage(const QString &level, const QString &source, const QString &text, const QString &locator)
{
    m_log->append(level, source, text, locator);

    // 输出通道桥（对位 VSCode 各进程输出到 IOutputChannel.append）：同一条消息流同时
    // 落入默认 "main" 通道，让 OutputViewPane 经 IOutputService 消费（非第二套数据源）。
    if (m_outputService)
    {
        const log::LogLevel levelEnum = log::levelFromName(level);
        m_outputService->appendToChannel(QStringLiteral("main"), text, levelEnum);
    }

    // 诊断桥（对位 VSCode：诊断生产经 IMarkerService.changeOne，Problems 视图从 marker 读）。
    // 本仓 error/warn 级日志即诊断源：同步写入 MarkerService，使 MarkersView 走基准数据源，
    // 而非直接把 LogService 当诊断表（那属形式空壳）。severityFromLevel 映射级别。
    using namespace nextpilot::plotscope::markers;
    const MarkerSeverity severity = severityFromLevel(level);
    if (severity == MarkerSeverity::Error || severity == MarkerSeverity::Warning)
    {
        IMarkerData data;
        data.severity = severity;
        data.message = text;
        data.source = source;
        data.startLineNumber = 1;
        data.startColumn = 1;
        data.endLineNumber = 1;
        data.endColumn = 1;
        MarkerService::instance().changeOne(source, locator, {data});
    }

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

// 对位 VSCode IViewDescriptorService getter（ViewsService 在此有完整定义，可 static_cast 第二基类）。
IViewDescriptorService *Workbench::viewDescriptorService() const
{
    return m_views ? static_cast<IViewDescriptorService *>(m_views) : nullptr;
}

} // namespace nextpilot::plotscope::workbench
