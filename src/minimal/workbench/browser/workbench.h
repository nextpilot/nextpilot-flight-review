#pragma once

#include "platform/environment/common/environment.h"
#include "platform/storage/common/storage.h"
#include "platform/workspace/common/workspace.h"
#include "platform/notification/common/notification.h"
#include "platform/dialogs/common/dialogs.h"

#include "workbench/common/contributions.h"

#include "platform/quickinput/browser/commandsQuickAccess.h"
#include "platform/quickinput/common/quickInput.h"
#include "platform/quickinput/common/quickAccess.h"
#include "platform/configuration/common/configuration.h"
#include "log/common/logService.h"
#include "workbench/services/output/common/output.h"
#include "workbench/browser/parts/statusbar/statusbarPart.h"
#include "product.h"
#include "parts/statusbar/statusbarPart.h"
#include "platform/commands/common/commands.h"
#include "base/common/lifecycle.h"
#include "platform/keybinding/common/keybindingsRegistry.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "workbench/services/layout/browser/layoutService.h"
#include "editor/contrib/documentSymbols/browser/outlineModel.h" // OutlineModelService（@ 符号的唯一数据源）
#include <QJsonObject>
#ifdef Q_OS_LINUX
#include <QElapsedTimer>
#endif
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
namespace nextpilot::plotscope::workbench {
class BrowserDialogHandler;
class NotificationsCenter;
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
namespace nextpilot::plotscope::workbench {
class MenuRegistry;
class IWorkbenchContributionsRegistry;
class WorkbenchContributionsRegistry;
class ExtensionService;
class ViewsRegistry;
class ViewProviderService;
class EditorResolverService;
class OpenWithEditorPicker;
class IExtensionService;
struct IExtensionDescription;
} // namespace nextpilot::plotscope::workbench
namespace nextpilot::plotscope::workbench::settings {
class ConfigurationService;
} // namespace nextpilot::plotscope::workbench::settings

class QEvent;
class QMenu;
class QAction;

namespace nextpilot::plotscope::workbench {
class IThemeService;
class IExtensionService;
class IExtensionService;
class IViewsService;
class IViewDescriptorService;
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
class AuxiliaryBarPart;
class EditorPart;
class ILifecycleService;
class Layout;
class PanelPart;
class BrowserTitlebarPart;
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
class Workbench : public SARibbonMainWindow, public IWorkbenchLayoutService
{
    Q_OBJECT
public:
    // 无边框窗体：UseRibbonFrame = SARibbon 自绘边框（ framelesshelper 接管
    // 拖拽/缩放/贴边），UseRibbonMenuBar = 用 ribbon 条而不是系统菜单栏。
    // spec：产品身份（标题/默认布局/模块清单）；工作台不按产品名分支，全部从 spec 取。
    //
    // serviceCollection：外层 bootstrap 预先建好的服务容器（对位 `workbench.ts` 的 initServices：
    // 全局 descriptor 已登记、容器已装好 singleton descriptor，再交给 `new Workbench(...)`）。
    // 传空 = 本类自建（单测/嵌入方直接构造 Workbench 的旧路径，行为与之前一致）。
    //
    // 层级口径：容器由**外层**建，工作台只往里补它自己的依赖描述符（环境/工作区/布局），
    // 与基准一致——`workbench/browser` 不登记全局服务，只有 `code/electron-browser/workbench`
    // 的 bootstrap 才调 registerWorkbenchServices()。
    explicit Workbench(
        const nextpilot::plotscope::product::IProductConfiguration &spec, const QString &settingsPath,
        const QString &extensionsDir = QString(), QWidget *parent = nullptr,
        std::shared_ptr<nextpilot::plotscope::instantiation::ServiceCollection> serviceCollection = nullptr);
    ~Workbench() override;

    // 组合根启动：建根容器 → registerWorkbenchServices（仅自建容器时）→ 贡献阶段 →
    // 外部扩展登记 → 扩展服务 initialize → build → 生命周期阶段 → restore。
    // 只启动一次，重复调用为空操作。对位 vs/workbench/browser/workbench.ts 的 Workbench.startup()。
    void startup();

    // 首次显示窗口（对位 VSCode 打开窗口的那一刻）：没有几何快照的首次启动整窗最大化，
    // 有快照沿用上次恢复出来的位置与大小。入口不再自己判断，只调这一句。
    void showWindow();

    // 扩展登记门面（从旧组合根迁入）：外部扩展在 startup 的 Starting 阶段前缓冲，
    // 之后统一 flush（防抢注：core 先 declare 占位）；内置专用入口允许 core.*/app.*。
    bool registerExtension(
        const IExtensionDescription &description,
        std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)> factory);
    bool registerBuiltinExtension(
        const IExtensionDescription &description,
        std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)> factory);

    // 壳内服务（VSCode Workbench 的 service collection；只暴露最小必要面）。
    nextpilot::plotscope::configuration::ConfigurationService &configuration() { return *m_configuration; }
    const nextpilot::plotscope::configuration::ConfigurationService &configuration() const { return *m_configuration; }
    nextpilot::plotscope::statusbar::StatusbarService &statusbarService() { return *m_statusbar; }
    const nextpilot::plotscope::statusbar::StatusbarService &statusbarService() const { return *m_statusbar; }
    nextpilot::plotscope::log::LogService &log() { return *m_log; }
    const nextpilot::plotscope::log::LogService &log() const { return *m_log; }
    // 输出通道服务（对位基准 IOutputService；未装配时为 nullptr）。
    nextpilot::plotscope::workbench::IOutputService *outputService() const { return m_outputService; }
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
    //   - 保存：关窗时把窗口几何 + ADS 布局 + ribbon 页签 + 已打开编辑器清单
    //     写入各自作用域（窗口→Application，布局/页签→Workspace）；
    //   - 恢复：开窗时读回并应用；缺失的部分安全降级（不影响启动）。
    void saveState();
    void restoreState();
    // 按 startup.recovery 档位重建上次打开的编辑器页签（对位基准
    // editorPart.loadState + restoreEditors）；在首次 showEvent、各面板就位后调用。
    void restoreEditors();
    bool hasSavedState() const;

    // IWorkbenchLayoutService（对位 VSCode layoutService.isVisible/setPartHidden）：
    // 供 Action2 的 run(accessor) 经 accessor.get(Extensions::LayoutService) 调用。
    bool isVisible(Parts part) const override;
    bool setPartHidden(bool hidden, Parts part) override;
    bool togglePart(Parts part) override;

    // 对位基准 zenMode（layoutState ZEN_MODE_ACTIVE）：进入时记录各外围 Part 的前态，
    // 退出按记录恢复。窗口级状态归 Workbench（与 toggleFullScreen 同层）。
    bool toggleZenMode();
    bool isZenMode() const { return m_zenMode; }

    // 诊断/测试用：工作台布局与各部件（VSCode Workbench 持 Part 的形状）。
    Layout *layout() const { return m_layout.get(); }
    BrowserTitlebarPart *titlebarPart() const { return m_parts.ribbon.get(); }
    ActivitybarPart *activitybarPart() const { return m_parts.activitybar.get(); }
    SidebarPart *sidebarPart() const { return m_parts.sidebar.get(); }
    PanelPart *panelPart() const { return m_parts.panel.get(); }
    AuxiliaryBarPart *auxiliaryBarPart() const { return m_parts.auxiliaryBar.get(); }
    EditorPart *editorPart() const { return m_parts.editor.get(); }
    ViewPane *viewPane() const { return m_parts.viewPane.get(); }
    // 工作台内工作台服务（诊断/测试用；模块侧按名字从服务容器取，不从这里伸手）。
    nextpilot::plotscope::workbench::IViewsService *viewsService() const { return m_viewsService; }
    // 对位 VSCode IViewDescriptorService（视图描述查询面，ViewsService 的第二接口子对象）。
    // 实现在 .cpp（ViewsService 在此为不完整类型，static_cast 到第二基类需完整定义）。
    nextpilot::plotscope::workbench::IViewDescriptorService *viewDescriptorService() const;
    // 组合根持有的三个独立视图注册表（对位基准三个 registry/service，无聚合 facade）。
    nextpilot::plotscope::workbench::ViewsRegistry *viewsRegistry() const { return m_viewsRegistry; }
    nextpilot::plotscope::workbench::ViewProviderService *viewProviderService() const { return m_viewProviderService; }
    nextpilot::plotscope::workbench::EditorResolverService *editorResolver() const { return m_editorResolver; }
    nextpilot::plotscope::workbench::IEditorService *editorService() const { return m_editorService; }
    // 产品声明的默认工作区文件夹；空 = 未指定。
    QString workspaceFolder() const { return m_spec.workspaceFolder; }
    // 视图标题栏动作（VSCode `viewPane.menuActions.push()`）：contrib 侧给某视图直接挂一个
    // QAction，不走 contributes.menus 声明。dock 已建时立即重挂，否则随下次 addDock 生效。
    void addViewTitleAction(const QString &viewId, QAction *action);
    // 状态栏写入面（`IStatusbarService` 工作台内实现）：工作台外不再直接摸 QStatusBar。
    StatusbarPart *statusbar() const { return m_parts.statusbar.get(); }
    WorkbenchThemeService *themeManager() const { return m_theme; }
    CommandsRegistry *commandRegistry() const { return m_commands; }
    KeybindingsRegistry *keybindingRegistry() const { return m_keybindings.get(); }
    CommandPalette *commandPalette() const { return m_commandPalette; }

    // 命令面板/快捷键（测试与 UI 驱动共用）。
    void showCommandPalette();
    void showQuickSwitch();
    bool executeCommand(const QString &id, QString *error = nullptr);
    void openKeybindingDialog();
    // 重建快捷键 QAction（对位基准 IKeybindingService 重载后重新分派）。测试与 UI 驱动共用。
    void rebuildKeybindingActions();

private:
    void declareViewToggleCommands();
    // 空组水印条目装配（对位 VSCode editorGroupWatermark.ts 的 entries）：必须在命令
    // 注册表与键位注册表就绪之后调用，否则拿不到命令元数据与键位文本。
    void applyEditorWatermark();
    // 停靠体系建立后的通栏拼装：ActivityBarCompositeBar | dock 容器（Workbench 装配）。
    void ensureActivityShell();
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
    // 退出钩子：把窗口态与工作台布局落进运行态 storage（同一键只一条真相）。
    // 落盘失败只提示不阻断——退出路径不该因为磁盘问题卡住用户。
    void closeEvent(QCloseEvent *event) override;

    // 启动期数据现场恢复：只按 startup.recovery 档位决定是否真的读回数据；
    // 窗口态/布局的恢复在 restoreState（storage）。会话快照文件已退役。
    void restoreWorkspaceData();

    // 命令层：统一命令 + Palette + keybinding。
    void buildCommandLayer();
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
    // ":" 行号 provider：解析 query 行号，命中范围则生成单个跳转项。
    // 只产单个候选而非按 blockCount 全量枚举，避免大文件下候选集与 UI 重建爆炸。
    QList<CommandPalette::Item> buildLineItems(const QString &query) const;
    // "@" 符号 provider：扫描活动文本编辑器的文档，抽取类/函数/枚举等声明行，
    // 命中项的 action 调 revealLineInCenter（对位 VSCode Go to Symbol in Editor）。
    QList<CommandPalette::Item> buildSymbolItems(const QString &query) const;
    // "#" 工作区符号 provider（对位 VSCode SymbolsQuickAccessProvider，prefix '#'）：
    // 遍历工作区文件，经 OutlineModelService + 语言层符号 provider 取符号，
    // 候选 action 打开文件并 reveal 到符号行。与 "@"（活动编辑器符号）语义不同。
    QList<CommandPalette::Item> buildWorkspaceSymbolItems(const QString &query) const;
    // "%" 文件搜索 provider：遍历 workspaceFolder，按文件名/相对路径做候选，
    // 命中项的 action 复用 file-explorer 的打开链路（editorService）。
    QList<CommandPalette::Item> buildFileItems(const QString &query) const;
    // 按文件路径打开到编辑器（对位 VSCode IFileService.resolve + editorService.openEditor）：
    // 先 editorViewTypeFor 选承载视图，再 openEditor；Ctrl+O 文件对话框与 "%" 文件搜索共用。
    void openEditorForPath(const QString &path);
    // "?" 全文搜索 provider（对位 VSCode workbench.action.findInFiles / textSearch）：
    // 经 ISearchService.textSearch 在工作区逐行匹配，结果带行号跳到命中处。
    QList<CommandPalette::Item> buildTextSearchItems(const QString &query) const;
    void applyKeybindingConfig();
    void saveKeybindingConfig();

    bool eventFilter(QObject *watched, QEvent *event) override;

    // [B4c] 无边框窗口 1px 外沿描边：浅色主题下整窗与周围白背景融合，窗口范围分辨不出。
    // 基准 layout.ts updateWindowBorder：fullscreen 不画；激活用 window.activeBorder、
    // 失焦用 window.inactiveBorder（missing 回退 active）。取色判定纯函数在 layout.h。
    void paintEvent(QPaintEvent *event) override;
    // 激活/失焦切换时重绘，让描边按两 token 换色（基准 active/inactive container class）。
    void changeEvent(QEvent *event) override;

    // 产品身份快照：装配层注入，工作台只读；不含任何产品分支判断。
    const nextpilot::plotscope::product::IProductConfiguration m_spec;
    // 组合根拥有的服务/注册表；Workbench 只借用，不创建。
    nextpilot::plotscope::instantiation::InstantiationService *m_services = nullptr;
    nextpilot::plotscope::workbench::IWorkbenchContributionsRegistry *m_contributionRegistry = nullptr;
    nextpilot::plotscope::workbench::ViewsRegistry *m_viewsRegistry = nullptr;
    nextpilot::plotscope::workbench::ViewProviderService *m_viewProviderService = nullptr;
    nextpilot::plotscope::workbench::EditorResolverService *m_editorResolver = nullptr;
    // 编辑器选型 QuickPick（对位基准 OpenWithEditorPicker，reopenWithEditor 与 explorer.openWith 共用选型语义）。
    std::unique_ptr<nextpilot::plotscope::workbench::OpenWithEditorPicker> m_openWithPicker;
    // 服务面借用指针：命令执行归 CommandService、扩展生命周期归 IExtensionService。
    nextpilot::plotscope::commands::CommandService *m_commandService = nullptr;
    nextpilot::plotscope::workbench::IExtensionService *m_extensionService = nullptr;
    // 工作台：布局（ADS 唯一持有者）+ 六个 Part + 视图面板（VSCode Workbench 结构）。
    // 布局部件容器（本仓内部类，基准无对位）；避开基准 enum workbench::Parts 的通用词占用，
    // 成员名 m_parts 不变（对位基准 Workbench 的 parts 集合）。
    struct WorkbenchParts
    {
        std::unique_ptr<BrowserTitlebarPart> ribbon;
        std::unique_ptr<ActivitybarPart> activitybar;
        std::unique_ptr<SidebarPart> sidebar;
        std::unique_ptr<PanelPart> panel;
        std::unique_ptr<AuxiliaryBarPart> auxiliaryBar;
        std::unique_ptr<EditorPart> editor;
        std::unique_ptr<StatusbarPart> statusbar;
        std::unique_ptr<ViewPane> viewPane;
    };
    std::unique_ptr<Layout> m_layout;
    WorkbenchParts m_parts;
    struct IntentDispatch;
    std::function<void(const QString &, const QString &, const QString &)> m_dispatch;
    // 借用组合根的**唯一**命令表（CommandService 持有同一张）；工作台不再自建第二张。
    CommandsRegistry *m_commands = nullptr;
    std::unique_ptr<KeybindingsRegistry> m_keybindings;
    CommandPalette *m_commandPalette = nullptr;

    // 对位基准 zenMode 状态（LayoutStateKeys.ZEN_MODE_ACTIVE）：true 时记录进入前的
    // 外围 Part 显隐，退出按记录恢复——ZenMode 期间显隐态不持久化（基准 zenModeIgnore）。
    bool m_zenMode = false;
    struct
    {
        bool sidebar = false;
        bool panel = false;
        bool auxiliaryBar = false;
        bool activityBar = false;
        bool statusBar = false;
    } m_zenRestore;
    // 对位基准 IsMainEditorCenteredLayoutContext（layoutState EDITOR_CENTERED_LAYOUT）。
    bool m_centeredLayout = false;

    // 对位基准 CustomizeLayoutAction._currentQuickPick：面板打开期间保活（toggle 再点=关闭）。
    std::shared_ptr<quickinput::IQuickPick> m_customizeLayoutPick;
    // 快速访问 provider（对位 VSCode IQuickAccessProvider）：default / ">" 命令 / ":" 行号 /
    // "@" 符号 / "#" 工作区符号 / "%" 文件搜索。面板只持有裸指针，所有权归这里的 unique_ptr。
    std::unique_ptr<IQuickAccessProvider> m_defaultProvider;
    std::unique_ptr<IQuickAccessProvider> m_commandsProvider;
    std::unique_ptr<IQuickAccessProvider> m_gotoProvider;
    std::unique_ptr<IQuickAccessProvider> m_symbolsProvider;
    std::unique_ptr<IQuickAccessProvider> m_workspaceSymbolsProvider;
    std::unique_ptr<IQuickAccessProvider> m_filesProvider;
    std::unique_ptr<IQuickAccessProvider> m_textSearchProvider;
    // 大纲模型服务（对位 IOutlineModelService）："@" 符号面板只读这一份模型，壳里不再持有
    // 任何语言语法知识（provider 归语言层 ps_language_service）。
    // mutable：缓存可在大纲模型内懒建，buildSymbolItems 是 const 查询。
    mutable ::nextpilot::plotscope::editor::OutlineModelService m_outlineModelService;
    // 内置 search result provider 注册句柄（对位基准 registerSearchResultProvider 的消费者）。
    std::unique_ptr<::nextpilot::plotscope::base::IDisposable> m_searchProviderRegistration;
    std::unique_ptr<::nextpilot::plotscope::base::IDisposable> m_textSearchProviderRegistration;
    QList<QAction *> m_keybindingActions;
    // files.autoSave 自动保存控制器（对位 files.contribution.ts 的 auto save 行为，F13）。
    std::unique_ptr<class EditorAutoSave> m_autoSave;
    // autoSave 的保存动作：只保存活动且脏、且已落盘（非 untitled）的编辑器。
    // untitled 自动保存需弹另存对话框，不符合后台自动保存语义——如实跳过（形态差异登记）。
    bool saveDirtyEditorForAutoSave();
    QString m_pendingChordCommand;
    int m_chordToken = 0;
    // 工作台内工作台服务（VSCode 对位：ViewsService/EditorService/StatusbarService 都在
    // workbench 侧，装配层不再各持一半）。窗口拥有，注册进服务容器后模块按名取用。
    ViewsService *m_views = nullptr;
    EditorService *m_editor = nullptr;
    // 状态栏项控件：id → QLabel，按 ContributedStatus.alignment/priority 排布。

    // 对话框启动器（组合根注入；见 setDialogLauncher）。
    std::function<bool(const QString &)> m_dialogLauncher;
    // 启动恢复执行者（组合根注入；见 setWorkspaceDataRestorer）。
    std::function<void()> m_workspaceDataRestorer;
    // 服务缺失只诊断一次，避免 closeEvent/析构各报一遍。
    mutable bool m_storageWarned = false;
    // 是否有过几何快照：首次启动为 false，showWindow() 据此走 showMaximized。
    bool m_windowStateRestored = false;
    WorkbenchThemeService *m_theme = nullptr;

    // 壳内服务由根容器按 descriptor 创建并 dispose（对位 VSCode serviceCollection），这里只存取用指针。
    nextpilot::plotscope::configuration::ConfigurationService *m_configuration = nullptr;
    nextpilot::plotscope::statusbar::StatusbarService *m_statusbar = nullptr;
    nextpilot::plotscope::log::LogService *m_log = nullptr;
    nextpilot::plotscope::workbench::IOutputService *m_outputService = nullptr;
    std::function<bool(const QString &, QString *)> m_invokeCommand;
    std::function<bool(const QString &, const QHash<QString, QVariant> &)> m_evalWhen; // keybinding when 条件求值回调
    // Ribbon 页/组读回服务（裁定 52442006 Step 4）：未装配（bare 工作台）为 nullptr。
    nextpilot::plotscope::workbench::MenuRegistry *m_menuRegistry = nullptr;
    // 视图/编辑器服务接口面（= m_views / m_editor 的接口子对象；未装配为 nullptr）。
    nextpilot::plotscope::workbench::IViewsService *m_viewsService = nullptr;
    nextpilot::plotscope::workbench::IEditorService *m_editorService = nullptr;
    // 会话恢复 / Ribbon 布局的惰性标志；随窗口存亡。
    bool m_sessionRestored = false;   // 会话恢复只跑一次（首次显示后）
    bool m_ribbonLaidOut = false;     // 是否已按真实宽度重建过 ribbon
    bool m_layoutNeedsRepair = false; // 恢复出了坏快照：窗口显示后按声明把区域页签归位

    // IL2LR5：无边框窗口边缘 resize 转发状态。SAFramelessHelper 的 eventFilter 只装在
    // mainWindow 上，落在状态栏/ADS dock/系统按钮栏等子控件上的边缘鼠标事件被吞、到不了它。
    // 这里在 qApp 级 filter 里把命中窗口外缘的按键序列转发回 mainWindow，交回框架既有 resize
    // 状态机处理（纯 Qt、跨平台，不动 vendored）。m_resizeForwarding 标记一次拖拽进行中，
    // 保证 press 命中后即便鼠标移出窄命中带，move/release 仍持续转发直到松开。
    bool m_resizeForwarding = false;

#ifdef Q_OS_LINUX
    // Linux 拖拽贴边分屏：标题栏左键按下切 QWindow::startSystemMove() 把拖动还给
    // WM（Mutter/KWin 的贴边半屏预览/四角分屏只对 WM 接管的拖动生效），系统接管
    // 后 Qt 收不到后续事件，双击最大化由这里自己判定（对齐 SAFramelessHelper 的
    // 语义：快速二连按同位置 → 最大化/还原切换）。startSystemMove 失败（如
    // offscreen 平台）不吞事件，SAFramelessHelper 模拟拖拽兜底，行为不变。
    bool isTitleBarDragTarget(const QPoint &globalPos) const;
    QElapsedTimer m_titlePressTimer; // 上次标题栏按下时刻（双击判定）
    QPoint m_titlePressPos;          // 上次标题栏按下位置（窗口本地逻辑坐标）
    bool m_titlePressValid = false;
#endif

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
    // 文件对话框服务，原生渲染委托由本组合根注入。
    dialogs::IFileDialogService *m_fileDialogService = nullptr;
    // 关闭生命周期服务（对位基准 @ILifecycleService）：onWillShutdown 订阅落盘。
    ILifecycleService *m_lifecycleService = nullptr;
    std::unique_ptr<base::IDisposable> m_lifecycleSubscription;
    // 真实模态对话框渲染器（VSCode browser 层 DialogsCenter 对位）：订阅 DialogService
    // 的 willShow，把 model 的对话框用 QMessageBox/QInputDialog 渲染并同步写回结果。
    std::unique_ptr<BrowserDialogHandler> m_dialogHandler;
    // 通知中心浮层（VSCode NotificationsCenter 对位）：订阅 NotificationService.model，
    // 渲染 toast + 中心列表 + 进度 + 行为按钮；由 toggleNotifications 命令开合。
    std::unique_ptr<NotificationsCenter> m_notificationsCenter;
    settings::ConfigurationService *m_configurationSpecs = nullptr;
    // 空组水印的配置订阅（workbench.tips.enabled）：dispose 归 Workbench，避免
    // 服务侧持有回调而 this 已析构。
    std::unique_ptr<::nextpilot::plotscope::base::IDisposable> m_watermarkConfigSubscription;
    bool m_started = false;

    // 扩展登记 pending 队列（组合根门面）：startup 前缓冲的外部扩展，Starting 占位后 flush。
    struct PendingExtension
    {
        IExtensionDescription description;
        std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)> factory;
    };
    std::vector<PendingExtension> m_pendingExtensions;
    bool queueOrRegister(
        IExtensionDescription description,
        std::function<IWorkbenchContribution *(const nextpilot::plotscope::instantiation::ServicesAccessor &)> factory,
        bool builtin);

Q_SIGNALS:
    void messageAppended(const QString &level, const QString &source, const QString &text, const QString &locator);
};

} // namespace nextpilot::plotscope::workbench
