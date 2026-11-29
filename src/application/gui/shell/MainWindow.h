#pragma once

#include "AppContext.h"
#include "CommandPalette.h"
#include "ProductSpec.h"
#include "parts/StatusbarPart.h"
#include "command/CommandsRegistry.h"
#include "command/KeybindingRegistry.h"
#include <QJsonObject>
#include <QHash>
#include <QStringList>

class QLabel;

#include <memory>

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

namespace nextpilot::plotscope::command {
class CommandService;
}
namespace nextpilot::plotscope::instantiation {
class InstantiationService;
}
namespace nextpilot::plotscope::registry {
class MenuRegistry;
}

class QEvent;
class QMenu;
class QAction;

namespace nextpilot::plotscope::workbench {
class IFormatHints;
class IThemeService;
class IRibbonService;
class IExtensionService;
class IViewsService;
class IEditorService;
}

namespace nextpilot::plotscope::registry {
class MenuRegistry;
}

namespace nextpilot::plotscope::gui {

class ViewsService;
class EditorService;
class StatusbarService;
class KeybindingDialog;
}

namespace nextpilot::plotscope::gui {

using command::CommandDescriptor;
using command::CommandsRegistry;
using command::ContextKeyScope;
using command::KeybindingConflict;
using command::KeybindingRegistry;

class PreferencesIntentHandler;
class ActivitybarPart;
class EditorPart;
class Layout;
class PanelPart;
class RibbonPart;
class SidebarPart;
class ViewPane;
class ThemeManager;

// 主窗口：**只做骨架与装配，不含任何业务**。
//
// 这是「不让 MainWindow 变大」的直接落地：
//   - 窗口骨架（ribbon / dock / 画布区）在这里创建与摆放；
//   - 第三方组件的绑定规则全部在 Layout 与各 Part（唯一知道 SARibbon/ADS 的地方）；
//   - **它不认识任何功能视图**（不 include views/ 下任何头文件）。
//
// 视图之间的协作走 AppContext 的共享状态（星形而非网状）：
//   数据集树被双击 → 记下活动通道 → 绘图视图订阅到变化 → 取数渲染。
//   MainWindow 不参与这条链路。
//
// 装配顺序：
//   骨架 -> 声明标准插槽 -> 装模块（模块可自带界面）-> 绑定 ribbon -> 恢复上次状态。
class MainWindow : public SARibbonMainWindow
{
    Q_OBJECT
public:
    // 无边框窗体：UseRibbonFrame = SARibbon 自绘边框（ framelesshelper 接管
    // 拖拽/缩放/贴边），UseRibbonMenuBar = 用 ribbon 条而不是系统菜单栏。
    // spec：产品身份（标题/默认布局/模块清单）；壳不按产品名分支，全部从 spec 取。
    explicit MainWindow(nextpilot::plotscope::context::AppContext &appCtx,
                        const nextpilot::plotscope::registry::ProductSpec &spec = {}, QWidget *parent = nullptr);
    ~MainWindow() override;

    // 启动装配：建骨架、声明插槽、装载模块（GUI 模式）。
    // 启动装配：建骨架、声明插槽、装载模块（GUI 模式）。
    // services / extensions 可为空（裸壳反证冒烟：零服务、零模块）；
    // 命令执行与菜单注册表必需（壳自己也要派发动作）。
    void build(nextpilot::plotscope::instantiation::InstantiationService *services,
               nextpilot::plotscope::command::CommandService &commands,
               nextpilot::plotscope::workbench::IExtensionService *extensions,
               nextpilot::plotscope::registry::MenuRegistry &menus);

    // 对话框启动器注入（A2d 第⑤步）：组合根（gui_main）把按 id 触发的启动回调
    // 注进来，壳只存回调、零 libs/registry 引用；未注入（测试/极简装配）时
    // 对话框动作 no-op。返回值恒真——壳拿到回调即视为已处理。
    void setDialogLauncher(std::function<bool(const QString &actionId)> launcher)
    {
        m_dialogLauncher = std::move(launcher);
    }

    // 状态持久化（声明式快照）：
    //   - 保存：关窗时把窗口几何 + ADS 布局 + ribbon 页签写入 Workspace 作用域；
    //   - 恢复：开窗时读回并应用；缺失的部分安全降级（不影响启动）。
    void saveState();
    void restoreState();
    bool hasSavedState() const;

    // 诊断/测试用：工作台布局与各部件（VSCode Workbench 持 Part 的形状）。
    Layout *layout() const { return m_layout.get(); }
    RibbonPart *ribbonPart() const { return m_parts.ribbon.get(); }
    ActivitybarPart *activitybarPart() const { return m_parts.activitybar.get(); }
    SidebarPart *sidebarPart() const { return m_parts.sidebar.get(); }
    PanelPart *panelPart() const { return m_parts.panel.get(); }
    EditorPart *editorPart() const { return m_parts.editor.get(); }
    ViewPane *viewPane() const { return m_parts.viewPane.get(); }
    // 壳内工作台服务（诊断/测试用；模块侧按名字从服务容器取，不从这里伸手）。
    nextpilot::plotscope::workbench::IViewsService *viewsService() const { return m_viewsService; }
    nextpilot::plotscope::workbench::IEditorService *editorService() const { return m_editorService; }
    // 状态栏写入面（`IStatusbarService` 壳内实现）：壳外不再直接摸 QStatusBar。
    StatusbarPart *statusbar() const { return m_parts.statusbar.get(); }
    ThemeManager *themeManager() const { return m_theme; }
    CommandsRegistry *commandRegistry() const { return m_commands; }
    KeybindingRegistry *keybindingRegistry() const { return m_keybindings.get(); }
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
    QJsonObject captureState();
    bool applyState(const QJsonObject &state);
    bool dispatchAction(const QString &actionId, const QString &intentOp, const QString &data = QString());
    // 面板引用校验所需两源（产品默认布局 + 声明命中面服务）。
    void setPanelReferenceContext(const QList<registry::ProductPanelPlacement> &placements,
                                  workbench::IViewsService *viewsService = nullptr,
                                  workbench::IEditorService *editorService = nullptr);

    // 打开数据对话框已归 data 模块呈现层（D18a/A2a）：由模块自注册启动器
    // 对话框按 id 触发：启动器由组合根注入（A2d 第⑤步——壳零 libs/registry
    // 引用，DialogLauncherHub 的调用归 gui_main 装配），不 include 业务对话框。

    // 工作区预设：保存 = 输入名字后把源清单与画布布局写进 .psw；
    // 打开 = 列出现有预设选一个，按名整体重建。两步都落到 mod.workspace 的意图。

    // 窗口首次显示后：按真实宽度重排 ribbon。
    void showEvent(QShowEvent *event) override;

    // Workspace 里的工作台 UI 配置（Activity 顺序/显隐、侧栏显隐/宽度）。
    void applyWorkspaceUiConfig();
    void saveWorkspaceUiConfig();
    void refreshActivityBadges();
    // 把包 token + 模块 onAttach 声明的语义色合并灌进主题（验收 8）。
    void refreshThemeTokens();
    void toggleSideBar();
    // 退出钩子：把当前现场（源清单 + 画布布局 + 各面板会话态）写成会话快照。
    // 落盘失败只提示不阻断——退出路径不该因为磁盘问题卡住用户。
    void closeEvent(QCloseEvent *event) override;

    // 会话快照的写与读。config 段（sources+plots）是恢复数据现场的唯一依据，
    // session 段是各面板自述的运行态；两段各自降级，互不牵连。
    void writeSessionSnapshot();
    void restoreSessionSnapshot();

    // 命令层：统一命令 + Palette + keybinding。
    void buildCommandLayer();
    void registerContributionCommands();
    // 状态栏：把 QStatusBar 交给 StatusbarPart，并接上 StatusHub 真源。
    void setupStatusBar();

    void registerShellCommands();
    // shell 命令 op → GUI 动作分派（壳的 UI 实现，与 PreferencesIntentHandler 同类）。
    bool runShellAction(const QString &op, QString *error);
    void updateCommandContext();
    QList<CommandPalette::Item> buildCommandItems();
    QList<CommandPalette::Item> buildQuickItems() const;
    void rebuildKeybindingActions();
    void applyKeybindingConfig();
    void saveKeybindingConfig();

    bool eventFilter(QObject *watched, QEvent *event) override;

    nextpilot::plotscope::context::AppContext &m_appCtx;
    // 产品身份快照：装配层注入，壳只读；不含任何产品分支判断。
    const nextpilot::plotscope::registry::ProductSpec m_spec;
    // 服务面借用指针：命令执行归 CommandService、扩展生命周期归 IExtensionService。
    nextpilot::plotscope::command::CommandService *m_commandService = nullptr;
    nextpilot::plotscope::workbench::IExtensionService *m_extensionService = nullptr;
    // 工作台：布局（ADS 唯一持有者）+ 六个 Part + 视图面板（VSCode Workbench 结构）。
    struct Parts
    {
        std::unique_ptr<RibbonPart> ribbon;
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
    // 借用组合根的**唯一**命令表（CommandService 持有同一张）；壳不再自建第二张。
    CommandsRegistry *m_commands = nullptr;
    std::unique_ptr<KeybindingRegistry> m_keybindings;
    CommandPalette *m_commandPalette = nullptr;
    QList<QAction *> m_keybindingActions;
    QString m_pendingChordCommand;
    int m_chordToken = 0;
    // 壳内工作台服务（VSCode 对位：ViewsService/EditorService/StatusbarService 都在
    // workbench 侧，装配层不再各持一半）。窗口拥有，注册进服务容器后模块按名取用。
    ViewsService *m_views = nullptr;
    EditorService *m_editor = nullptr;
    StatusbarService *m_statusService = nullptr;
    // 状态栏项控件（验收 7）：id → QLabel，按 StatusSpec.side/priority 排布。
    // 启动期面板引用校验未命中清单（诊断/测试回读；空 = 全部命中工厂表）。
    QStringList m_panelReferenceIssues;

    // 对话框启动器（组合根注入；见 setDialogLauncher）。
    std::function<bool(const QString &)> m_dialogLauncher;
    ThemeManager *m_theme = nullptr; // 系统级主题管理，生命周期归宿主
    // 壳读回服务（A8b-M2 裁定 52441633 §三）：格式提示/扩展主题 token/Ribbon 页组
    // 都经 workbench 接口读回，MainWindow 不直连扩展注册表。借用指针，归装配层。
    const nextpilot::plotscope::workbench::IThemeService *m_themeService = nullptr;
    // Ribbon 页/组读回服务（裁定 52442006 Step 4）：未装配（bare 壳）为 nullptr。
    nextpilot::plotscope::workbench::IRibbonService *m_ribbonService = nullptr;
    nextpilot::plotscope::registry::MenuRegistry *m_menuRegistry = nullptr;
    // 视图/编辑器服务接口面（= m_views / m_editor 的接口子对象；未装配为 nullptr）。
    nextpilot::plotscope::workbench::IViewsService *m_viewsService = nullptr;
    nextpilot::plotscope::workbench::IEditorService *m_editorService = nullptr;
    // 系统级 preferences.open handler（打开全局偏好对话框）；随窗口存亡。
    PreferencesIntentHandler *m_preferencesHandler = nullptr;
    bool m_sessionRestored = false; // 会话恢复只跑一次（首次显示后）
    bool m_ribbonLaidOut = false;   // 是否已按真实宽度重建过 ribbon
};

} // namespace nextpilot::plotscope::gui
