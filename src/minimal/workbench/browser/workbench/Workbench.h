#pragma once

#include "platform/environment/include/environment/IEnvironmentService.h"
#include "platform/storage/include/storage/IStorageService.h"
#include "platform/workspace/include/workspace/IWorkspaceContextService.h"
#include "platform/notification/include/notification/INotificationService.h"
#include "platform/dialogs/include/dialogs/IDialogService.h"
#include "platform/telemetry/include/telemetry/ITelemetryService.h"

#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"

#include "CommandPalette.h"
#include "QuickAccessProvider.h"
#include "platform/configuration/common/ConfigurationService.h"
#include "log/common/LogService.h"
#include "StatusbarService.h"
#include "ProductConfiguration.h"
#include "parts/statusbar/StatusbarPart.h"
#include "platform/commands/common/CommandsRegistry.h"
#include "keybinding/KeybindingsRegistry.h"
#include "storage/IStorageService.h"
#include "workbench/common/contributions/IWorkbenchContribution.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"
#include <QJsonObject>
#include <QHash>
#include <QStringList>

class QLabel;

#include <functional>
#include <memory>
#include <vector>

// SARibbon（vendored，MIT）：提供**无边框窗体** + ribbon 条。
//
// 为什么 MainWindow 直接继承它：
//   用户明确要求「SARibbon 无边框窗体」。SARibbon 为此提供的正是
//   SARibbonMainWindow——它继承 QMainWindow，并内建：
//     · 无边框（framelesshelper 负责拖拽/缩放/贴边/最小化按钮）；
//     · ribbon 条的宿主（ribbonBar() 即 menuWidget()）；
//     · 窗口按钮组（最小化/最大化/关闭）。
//   自己再继承 QMainWindow 然后手工拼一套无边框逻辑，等于把 SARibbon
//   已经做好的轮子重造一遍——违背「已有的轮子不要重复造」。
//
// 于是外壳与第三方的关系很清晰：
//   MainWindow  继承 SARibbonMainWindow —— 窗体与 ribbon 的宿主，
//               同时承担 VSCode `Workbench` 的组装职责（持 Layout 与各 Part）
//
// 注意：这只影响 GUI 层。CLI（plotscope）不链接 Qt Widgets，保持纯净。
#include "SARibbonMainWindow.h"

#include <QShowEvent>

namespace nextpilot::plotscope::commands {
class CommandService;
class CommandsRegistry;
} // namespace nextpilot::plotscope::commands
namespace nextpilot::plotscope::instantiation {
class InstantiationService;
} // namespace nextpilot::plotscope::instantiation
namespace nextpilot::plotscope::workspace {
class WorkspaceService;
}
namespace nextpilot::plotscope::environment {
class EnvironmentService;
}
namespace nextpilot::plotscope::storage {
class StorageService;
}
namespace nextpilot::plotscope::notification {
class NotificationService;
}
namespace nextpilot::plotscope::dialogs {
class DialogService;
}
namespace nextpilot::plotscope::telemetry {
class NullTelemetryService;
}
namespace nextpilot::plotscope::workbench {
class MenuRegistry;
class IWorkbenchContributionsRegistry;
class WorkbenchContributionsRegistry;
class ExtensionService;
class ViewRegistry;
class IExtensionService;
struct ExtensionDescription;
} // namespace nextpilot::plotscope::workbench
namespace nextpilot::plotscope::workbench::settings {
class ConfigurationService;
} // namespace nextpilot::plotscope::workbench::settings

class QEvent;
class QMenu;
class QAction;

namespace nextpilot::plotscope::workbench {
class IThemeService;
class IThemeTokensService;
class IExtensionService;
class IExtensionService;
class IViewsService;
class IEditorService;
}

namespace nextpilot::plotscope::workbench {
class MenuRegistry;
}

namespace nextpilot::plotscope::workbench {

class ViewsService;
class EditorService;
class StatusbarService;
class KeybindingDialog;
}

namespace nextpilot::plotscope::workbench {

using commands::CommandsRegistry;
using commands::ContextKeyScope;
using commands::KeybindingConflict;
using commands::KeybindingsRegistry;

class ActivitybarPart;
class EditorPart;
class Layout;
class PanelPart;
class TitlebarPart;
class SidebarPart;
class ViewPane;
class WorkbenchThemeService;

// 主窗口：**只做骨架与装配，不含任何业务**。
//
// 这是「不让 MainWindow 变大」的直接落地：
//   - 窗口骨架（ribbon / dock / 画布区）在这里创建与摆放；
//   - 第三方组件的绑定规则全部在 Layout 与各 Part（唯一知道 SARibbon/ADS 的地方）；
//   - **它不认识任何功能视图**（不 include views/ 下任何头文件）。
//
// 视图之间的协作走 Workbench 的共享状态（星形而非网状）：
//   数据集树被双击 → 记下活动通道 → 绘图视图订阅到变化 → 取数渲染。
//   MainWindow 不参与这条链路。
//
// 装配顺序：
//   骨架 -> 声明标准插槽 -> 装模块（模块可自带界面）-> 绑定 ribbon -> 恢复上次状态。
class Workbench : public SARibbonMainWindow
{
    Q_OBJECT
public:
    // 无边框窗体：UseRibbonFrame = SARibbon 自绘边框（ framelesshelper 接管
    // 拖拽/缩放/贴边），UseRibbonMenuBar = 用 ribbon 条而不是系统菜单栏。
    // spec：产品身份（标题/默认布局/模块清单）；工作台不按产品名分支，全部从 spec 取。
    // 4/4：Workbench 成为组合根宿主——构造只收产品身份 + settings 路径 + 扩展根，
    // 不再从外部收 registry 引用；服务容器与各注册表由 startup() 内部建立。
    explicit Workbench(const nextpilot::plotscope::product::ProductConfiguration &spec, const QString &settingsPath,
                       const QString &extensionsDir = QString(), QWidget *parent = nullptr);
    ~Workbench() override;

    // 组合根启动：建根容器 → registerWorkbenchServices → 贡献阶段 → 外部扩展登记 →
    // 扩展服务 initialize → build → 生命周期阶段 → restore。只启动一次，重复调用为空操作。
    // 对位 vs/workbench/browser/workbench.ts 的 Workbench.startup()。
    void startup();

    // 扩展登记门面（从旧组合根迁入）：外部扩展在 startup 的 Starting 阶段前缓冲，
    // 之后统一 flush（防抢注：core 先 declare 占位）；内置专用入口允许 core.*/app.*。
    bool registerExtension(const ExtensionDescription &description, std::function<IWorkbenchContribution *()> factory);
    bool registerBuiltinExtension(const ExtensionDescription &description,
                                  std::function<IWorkbenchContribution *()> factory);

    // 壳内服务（VSCode Workbench 的 service collection；只暴露最小必要面）。
    nextpilot::plotscope::configuration::ConfigurationService &configuration() { return *m_configuration; }
    const nextpilot::plotscope::configuration::ConfigurationService &configuration() const { return *m_configuration; }
    nextpilot::plotscope::statusbar::StatusbarService &statusbarService() { return *m_statusbar; }
    const nextpilot::plotscope::statusbar::StatusbarService &statusbarService() const { return *m_statusbar; }
    nextpilot::plotscope::log::LogService &log() { return *m_log; }
    const nextpilot::plotscope::log::LogService &log() const { return *m_log; }
    // 组合根登记的服务容器；build() 之前为空。
    nextpilot::plotscope::instantiation::InstantiationService *services() const { return m_services; }
    nextpilot::plotscope::workbench::IExtensionService *extensionService() const { return m_extensionService; }
    // 内部扩展登记面：`registerExtension` 归实现类，接口只暴露生命周期。
    nextpilot::plotscope::workbench::ExtensionService *extensionImpl() const;
    // 对位基准 `Registry.as<IWorkbenchContributionsRegistry>(...)`：进程级单例。
    nextpilot::plotscope::workbench::IWorkbenchContributionsRegistry *contributions() const
    {
        return &nextpilot::plotscope::workbench::workbenchContributionsRegistry();
    }
    void appendMessage(const QString &level, const QString &source, const QString &text,
                       const QString &locator = QString());
    void setCommandHooks(std::function<bool(const QString &, QString *)> invoke,
                         std::function<bool(const QString &, const QHash<QString, QVariant> &)> when);
    bool invokeCommand(const QString &commandId, QString *error = nullptr) const;
    bool evaluateWhen(const QString &when, const QHash<QString, QVariant> &extra = {}) const;

    // 启动装配：建骨架、声明插槽、装载模块（GUI 模式）。
    // services / extensions 可为空（空工作台反证冒烟：零服务、零模块）；
    // 命令执行与菜单注册表必需（工作台自己也要派发动作）。
    void build(nextpilot::plotscope::instantiation::InstantiationService *services,
               nextpilot::plotscope::commands::CommandService &commands,
               nextpilot::plotscope::workbench::IExtensionService *extensions,
               nextpilot::plotscope::workbench::MenuRegistry &menus);

    // 对话框启动器注入（A2d 第⑤步）：组合根（gui_main）把按 id 触发的启动回调
    // 注进来，工作台只存回调、零 libs/registry 引用；未注入（测试/极简装配）时
    // 对话框动作 no-op。返回值恒真——工作台拿到回调即视为已处理。
    void setDialogLauncher(std::function<bool(const QString &actionId)> launcher)
    {
        m_dialogLauncher = std::move(launcher);
    }

    // 启动"恢复现场"的执行者注入（外缝）：工作台只判断自己是否要恢复（startup.recovery 档位），
    // 恢复哪门业务（打开哪些源、摄取什么数据）由组合根决定——工作台零业务 op 字面量。
    // 未注入（空工作台/测试）时 full 档按 layout 处理：只还原布局，不发任何业务请求。
    void setWorkspaceDataRestorer(std::function<void()> restorer) { m_workspaceDataRestorer = std::move(restorer); }

    // 状态持久化（声明式快照）：
    //   - 保存：关窗时把窗口几何 + ADS 布局 + ribbon 页签写入 Workspace 作用域；
    //   - 恢复：开窗时读回并应用；缺失的部分安全降级（不影响启动）。
    void saveState();
    void restoreState();
    bool hasSavedState() const;

    // 诊断/测试用：工作台布局与各部件（VSCode Workbench 持 Part 的形状）。
    Layout *layout() const { return m_layout.get(); }
    TitlebarPart *titlebarPart() const { return m_parts.ribbon.get(); }
    ActivitybarPart *activitybarPart() const { return m_parts.activitybar.get(); }
    SidebarPart *sidebarPart() const { return m_parts.sidebar.get(); }
    PanelPart *panelPart() const { return m_parts.panel.get(); }
    EditorPart *editorPart() const { return m_parts.editor.get(); }
    ViewPane *viewPane() const { return m_parts.viewPane.get(); }
    // 工作台内工作台服务（诊断/测试用；模块侧按名字从服务容器取，不从这里伸手）。
    nextpilot::plotscope::workbench::IViewsService *viewsService() const { return m_viewsService; }
    // 组合根持有的视图注册表。
    nextpilot::plotscope::workbench::ViewRegistry *viewRegistry() const { return m_viewRegistry; }
    nextpilot::plotscope::workbench::IEditorService *editorService() const { return m_editorService; }
    // 产品声明的默认工作区文件夹；空 = 未指定。
    QString workspaceFolder() const { return m_spec.workspaceFolder; }
    // 扩展声明清单的文本快照（对位 CLI `--contributions`）：core.*/app.skeleton 为壳保留 owner。
    // 入口只调本方法，不 include workbench/common/* 的 ViewRegistry 头（4/4 验收）。
    // businessOwners 非 0 表示有外部 owner 混入（CLI 以此判失败）。
    struct ContributionDump
    {
        QStringList lines;
        int businessOwners = 0;
    };
    ContributionDump contributionDump() const;
    // 状态栏写入面（`IStatusbarService` 工作台内实现）：工作台外不再直接摸 QStatusBar。
    StatusbarPart *statusbar() const { return m_parts.statusbar.get(); }
    WorkbenchThemeService *themeManager() const { return m_theme; }
    CommandsRegistry *commandRegistry() const { return m_commands; }
    KeybindingsRegistry *keybindingRegistry() const { return m_keybindings.get(); }
    CommandPalette *commandPalette() const { return m_commandPalette; }
    // 诊断/测试：启动期面板引用校验未命中清单（空 = 全部命中工厂表）。
    // 两源（A2d 第②步：旧包声明面退场）：Activity panelTypes+centralPanel / 产品默认布局。
    QStringList panelReferenceIssues() const { return m_panelReferenceIssues; }

    // 命令面板/快捷键（测试与 UI 驱动共用）。
    void showCommandPalette();
    void showQuickSwitch();
    bool executeCommand(const QString &id, QString *error = nullptr);
    void openKeybindingDialog();

private:
    void declareViewToggleCommands();
    // 停靠体系建立后的通栏拼装：ActivityBar | dock 容器（Workbench 装配）。
    void ensureActivityShell();
    // 启动期校验：声明侧引用的视图 id 必须命中声明面。
    QStringList missingPanelTypes() const;
    // 页签显隐（视图页逐页开关；联动 Activity 归本层）。
    bool setDockPageVisible(const QString &pageKey, bool visible);
    // 声明式窗口状态快照（几何 + ADS 布局 + ribbon 页签）。
    // 运行态分两处落盘（VSCode 同形状）：窗口几何 → Application，工作台布局 → Workspace。
    QJsonObject captureWindowState();
    QJsonObject captureWorkbenchLayout();
    void applyWindowState(const QJsonObject &state);
    void applyWorkbenchLayout(const QJsonObject &state);
    int ribbonPage() const;
    void warnStorageMissing() const;
    // 旧版把两处混在 settings 的 window/state；首次启动搬到 storage 后清旧键，避免两个真相。
    void migrateLegacyWindowState(nextpilot::plotscope::storage::IStorageService *storage);
    nextpilot::plotscope::storage::IStorageService *storage() const;
    bool dispatchAction(const QString &actionId, const QString &commandId, const QString &data = QString());
    // 面板引用校验所需两源（产品默认布局 + 声明命中面服务）。
    void setPanelReferenceContext(const QList<product::ProductPanelPlacement> &placements,
                                  workbench::IViewsService *viewsService = nullptr,
                                  workbench::IEditorService *editorService = nullptr);

    // 打开数据对话框已归 data 模块呈现层（D18a/A2a）：由模块自注册启动器
    // 对话框按 id 触发：启动器由组合根注入（A2d 第⑤步——工作台零 libs/registry
    // 引用，DialogService 的调用归 gui_main 装配），不 include 业务对话框。

    // 工作区预设：保存 = 输入名字后把源清单与画布布局写进 .psw；
    // 打开 = 列出现有预设选一个，按名整体重建。两步都落到 mod.workspace 的意图。

    // 窗口首次显示后：按真实宽度重排 ribbon。
    void showEvent(QShowEvent *event) override;

    // Workspace 里的工作台 UI 配置（Activity 顺序/显隐、侧栏显隐/宽度）。
    void applyWorkspaceUiConfig();
    void saveWorkspaceUiConfig();
    // 把包 token + 模块 onAttach 声明的语义色合并灌进主题（验收 8）。
    void refreshThemeTokens();
    void toggleSideBar();
    // 退出钩子：把窗口态与工作台布局落进运行态 storage（同一键只一条真相）。
    // 落盘失败只提示不阻断——退出路径不该因为磁盘问题卡住用户。
    void closeEvent(QCloseEvent *event) override;

    // 启动期数据现场恢复：只按 startup.recovery 档位决定是否真的读回数据；
    // 窗口态/布局的恢复在 restoreState（storage）。会话快照文件已退役。
    void restoreWorkspaceData();

    // 命令层：统一命令 + Palette + keybinding。
    void buildCommandLayer();
    void registerContributionCommands();
    // 状态栏：把 QStatusBar 交给 StatusbarPart，并接上 StatusbarService 真源。
    void setupStatusBar();

    void registerShellCommands();
    // shell 命令 op → GUI 动作分派（工作台的 UI 实现，与 PreferencesIntentHandler 同类）。
    bool runShellAction(const QString &op, QString *error);
    bool hasFocusedMultiTabEditor() const;
    void updateEditorMultiTabContext();
    void updateCommandContext();
    QList<CommandPalette::Item> buildCommandItems();
    QList<CommandPalette::Item> buildQuickItems() const;
    // ":" 行号 provider：解析 query 行号，命中范围则生成单个跳转项（A0-M7j）。
    // 只产单个候选而非按 blockCount 全量枚举，避免大文件下候选集与 UI 重建爆炸。
    QList<CommandPalette::Item> buildLineItems(const QString &query) const;
    // "@" 符号 provider（A0-M7j）：扫描活动文本编辑器的文档，抽取类/函数/枚举等声明行，
    // 命中项的 action 调 revealLineInCenter（对位 VSCode Go to Symbol in Editor）。
    QList<CommandPalette::Item> buildSymbolItems(const QString &query) const;
    // "%" 文件搜索 provider（A0-M7j）：遍历 workspaceFolder，按文件名/相对路径做候选，
    // 命中项的 action 复用 file-explorer 的打开链路（editorService）。
    QList<CommandPalette::Item> buildFileItems(const QString &query) const;
    void rebuildKeybindingActions();
    void applyKeybindingConfig();
    void saveKeybindingConfig();

    bool eventFilter(QObject *watched, QEvent *event) override;

    // 产品身份快照：装配层注入，工作台只读；不含任何产品分支判断。
    const nextpilot::plotscope::product::ProductConfiguration m_spec;
    // 组合根拥有的服务/注册表；Workbench 只借用，不创建。
    nextpilot::plotscope::instantiation::InstantiationService *m_services = nullptr;
    nextpilot::plotscope::workbench::IWorkbenchContributionsRegistry *m_contributionRegistry = nullptr;
    nextpilot::plotscope::workbench::ViewRegistry *m_viewRegistry = nullptr;
    // 服务面借用指针：命令执行归 CommandService、扩展生命周期归 IExtensionService。
    nextpilot::plotscope::commands::CommandService *m_commandService = nullptr;
    nextpilot::plotscope::workbench::IExtensionService *m_extensionService = nullptr;
    // 工作台：布局（ADS 唯一持有者）+ 六个 Part + 视图面板（VSCode Workbench 结构）。
    struct Parts
    {
        std::unique_ptr<TitlebarPart> ribbon;
        std::unique_ptr<ActivitybarPart> activitybar;
        std::unique_ptr<SidebarPart> sidebar;
        std::unique_ptr<PanelPart> panel;
        std::unique_ptr<EditorPart> editor;
        std::unique_ptr<StatusbarPart> statusbar;
        std::unique_ptr<ViewPane> viewPane;
    };
    std::unique_ptr<Layout> m_layout;
    Parts m_parts;
    struct IntentDispatch;
    std::function<void(const QString &, const QString &, const QString &)> m_dispatch;
    // 借用组合根的**唯一**命令表（CommandService 持有同一张）；工作台不再自建第二张。
    CommandsRegistry *m_commands = nullptr;
    std::unique_ptr<KeybindingsRegistry> m_keybindings;
    CommandPalette *m_commandPalette = nullptr;
    // 快速访问 provider（对位 VSCode IQuickAccessProvider）：default / ">" 命令 / ":" 行号 /
    // "@" 符号 / "%" 文件搜索。面板只持有裸指针，所有权归这里的 unique_ptr。
    std::unique_ptr<QuickAccessProvider> m_defaultProvider;
    std::unique_ptr<QuickAccessProvider> m_commandsProvider;
    std::unique_ptr<QuickAccessProvider> m_gotoProvider;
    std::unique_ptr<QuickAccessProvider> m_symbolsProvider;
    std::unique_ptr<QuickAccessProvider> m_filesProvider;
    QList<QAction *> m_keybindingActions;
    QString m_pendingChordCommand;
    int m_chordToken = 0;
    // 工作台内工作台服务（VSCode 对位：ViewsService/EditorService/StatusbarService 都在
    // workbench 侧，装配层不再各持一半）。窗口拥有，注册进服务容器后模块按名取用。
    ViewsService *m_views = nullptr;
    EditorService *m_editor = nullptr;
    // 状态栏项控件（验收 7）：id → QLabel，按 StatusbarEntry.side/priority 排布。
    // 启动期面板引用校验未命中清单（诊断/测试回读；空 = 全部命中工厂表）。
    QStringList m_panelReferenceIssues;

    // 对话框启动器（组合根注入；见 setDialogLauncher）。
    std::function<bool(const QString &)> m_dialogLauncher;
    // 启动恢复执行者（组合根注入；见 setWorkspaceDataRestorer）。
    std::function<void()> m_workspaceDataRestorer;
    // 服务缺失只诊断一次，避免 closeEvent/析构各报一遍。
    mutable bool m_storageWarned = false;
    WorkbenchThemeService *m_theme = nullptr;

    // 壳内服务由根容器按 descriptor 创建并 dispose（对位 VSCode serviceCollection），这里只存取用指针。
    nextpilot::plotscope::configuration::ConfigurationService *m_configuration = nullptr;
    nextpilot::plotscope::statusbar::StatusbarService *m_statusbar = nullptr;
    nextpilot::plotscope::log::LogService *m_log = nullptr;
    std::function<bool(const QString &, QString *)> m_invokeCommand;
    std::function<bool(const QString &, const QHash<QString, QVariant> &)> m_evalWhen; // 系统级主题管理，生命周期归宿主
    // 工作台读回服务（A8b-M2 裁定 52441633 §三）：格式提示/扩展主题 token/Ribbon 页组
    // 都经 workbench 接口读回，MainWindow 不直连扩展注册表。借用指针，归装配层。
    const nextpilot::plotscope::workbench::IThemeTokensService *m_themeTokensService = nullptr;
    // Ribbon 页/组读回服务（裁定 52442006 Step 4）：未装配（bare 工作台）为 nullptr。
    nextpilot::plotscope::workbench::MenuRegistry *m_menuRegistry = nullptr;
    // 视图/编辑器服务接口面（= m_views / m_editor 的接口子对象；未装配为 nullptr）。
    nextpilot::plotscope::workbench::IViewsService *m_viewsService = nullptr;
    nextpilot::plotscope::workbench::IEditorService *m_editorService = nullptr;
    // 系统级 preferences.open handler（打开全局偏好对话框）；随窗口存亡。
    bool m_sessionRestored = false; // 会话恢复只跑一次（首次显示后）
    bool m_ribbonLaidOut = false;   // 是否已按真实宽度重建过 ribbon

    // ---- 4/4 组合根宿主：Workbench 拥有根容器与全部壳服务实例 ----
    // 对位 VSCode `Workbench.initServices()` 建立的 service collection；本仓
    // InstantiationService 只存借用裸指针，故实例所有权归这里、容器只登记指针。
    // 声明顺序决定析构顺序：服务先于 Workbench 基类部件销毁（定稿风险项：扩展/贡献先于窗口清理）。
    const QString m_settingsPath;
    const QString m_extensionsDir;
    // 基准 startup() 的 `serviceCollection`：由入口建、交给根容器，按 descriptor 建实例。
    std::shared_ptr<instantiation::ServiceCollection> m_serviceCollection;
    // 根容器（对位 `new InstantiationService(serviceCollection, true)`）：实例由它创建并 dispose，
    // 下面各指针只是取用缓存，不得 delete。
    std::unique_ptr<instantiation::InstantiationService> m_rootServices;
    environment::IEnvironmentService *m_environmentService = nullptr;
    storage::IStorageService *m_storageService = nullptr;
    workspace::IWorkspaceContextService *m_workspaceService = nullptr;
    notification::INotificationService *m_notificationService = nullptr;
    dialogs::IDialogService *m_dialogService = nullptr;
    telemetry::ITelemetryService *m_telemetryService = nullptr;
    settings::ConfigurationService *m_configurationSpecs = nullptr;
    bool m_started = false;

    // 扩展登记 pending 队列（组合根门面）：startup 前缓冲的外部扩展，Starting 占位后 flush。
    struct PendingExtension
    {
        ExtensionDescription description;
        std::function<IWorkbenchContribution *()> factory;
    };
    std::vector<PendingExtension> m_pendingExtensions;
    bool queueOrRegister(ExtensionDescription description, std::function<IWorkbenchContribution *()> factory,
                         bool builtin);

Q_SIGNALS:
    void messageAppended(const QString &level, const QString &source, const QString &text, const QString &locator);
};

} // namespace nextpilot::plotscope::workbench
