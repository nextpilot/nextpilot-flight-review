#pragma once

#include <QList>
#include <QPoint>
#include <QPointer>
#include <QRect>
#include "base/browser/ui/actionbar/actionbar.h"
#include "workbench/browser/part.h"

#include <QHash>
#include <QStringList>

#include <functional>

class QAction;
class QMenu;
class QToolButton;
class SARibbonBar;
class SARibbonButtonGroupWidget;
class QWidget;

namespace nextpilot::plotscope::commands {
class CommandsRegistry;
}

namespace nextpilot::plotscope::workbench {
class IThemeService;
class MenuRegistry;
struct RibbonPageDescriptor;
struct RibbonGroupDescriptor;
}

namespace nextpilot::plotscope::workbench {

// Ribbon 部件（VSCode 对位 BrowserTitlebarPart：窗口顶部 chrome，本仓承载是 SARibbon）。
//
// SARibbonBar 由 QMainWindow 构造并通过 `attach()` 交给本部件接管；本部件不 delete 它
// （所有权仍在宿主窗口），只负责页签状态、可见页集合与最小/常规模式的工作台内口径。
// Ribbon 页/组/动作的构建体全部归本部件私有实现：绑定器只转发既有访问器，不持有
// 构建逻辑。
class BrowserTitlebarPart : public Part
{
public:
    using CommandDispatcher =
        std::function<void(const QString &actionId, const QString &commandId, const QString &data)>;

    BrowserTitlebarPart();

    // 接管宿主的 ribbon 控件；重复 attach 同一实例为空操作。
    void attach(SARibbonBar *bar);
    // 定义在 .cpp：QPointer<SARibbonBar>::data() 需要完整类型，头文件里只有前置声明。
    SARibbonBar *bar() const;

    // 页签下标口径（状态快照与 applyState 恢复共用）。
    int currentPage() const { return m_currentPage; }
    void setCurrentPage(int index) { m_currentPage = index; }
    int pendingPage() const { return m_pendingPage; }
    void setPendingPage(int index) { m_pendingPage = index; }

    // 上一轮实际建出来的页标签集合：applyWhenVisibility 靠它判断"要不要重建"。
    const QStringList &lastVisiblePages() const { return m_lastVisiblePages; }
    void setLastVisiblePages(QStringList pages) { m_lastVisiblePages = std::move(pages); }

    // when 求值器（由外壳注入；本部件不解析表达式，空 when 视为真）。
    void setWhenEvaluator(std::function<bool(const QString &)> evaluator) { m_whenEval = std::move(evaluator); }
    bool whenVisible(const QString &when) const;

    // 菜单注册表（借用；menubar/<pageId> 条目来源）。
    void setMenuRegistry(nextpilot::plotscope::workbench::MenuRegistry *menus) { m_menus = menus; }
    void setCommandsRegistry(nextpilot::plotscope::commands::CommandsRegistry *commands) { m_commands = commands; }
    // 意图调度回调（点击动作 → 外壳执行器）。
    void setCommandDispatcher(CommandDispatcher dispatcher) { m_dispatch = std::move(dispatcher); }

    // Layout Controls（对位 VSCode `workbench.layoutControl.type=both` 的标题栏右侧按钮组）：
    // 左栏/底面板/右栏显隐开关。状态来自外壳 IWorkbenchLayoutService.isVisible(Parts)，
    // 点击统一走命令分派（toggleSidebarVisibility / togglePanel / toggleAuxiliaryBar），
    // 本部件只画按钮 + 回写按下态，不自己持有区域状态。
    using LayoutVisibilityProvider = std::function<bool(const QString &part)>;
    void setLayoutVisibilityProvider(LayoutVisibilityProvider provider) { m_layoutVisibility = std::move(provider); }

    // 装配入口：把宿主的 ribbon 控件按工作台口径配置好并建出内容（幂等）。
    void createRibbon(SARibbonBar *ribbon);

    // 主题绑定：SARibbon 选择器归本部件，WorkbenchThemeService 只提供 token 实色。
    void applyTheme(const nextpilot::plotscope::workbench::IThemeService &theme);

    // 显式重建（装配完成点 / 菜单或贡献变化后由 Part 自触发）。
    void refresh() { rebuild(); }
    // 上下文变化后重算可见页：只有可见集合真的变了才重建 ribbon（避免抖动）。
    void refreshWhenVisible();
    // 本次会建出来的页标签集合（诊断/测试口径，与 rebuild 一致）。
    QStringList visibleRibbonPageLabels() const;

    // --- 页签切换 / 快照恢复 ---
    // 按 ribbon 页的 area（页 id）切页；越界或不认识返回 false。
    bool setRibbonPage(const QString &area);
    QString currentRibbonPageArea() const;
    int pendingRibbonPage() const;
    // 首次 showEvent 后恢复待恢复页（越界说明该页这次没装配出来，放弃）。
    bool applyPendingRibbonPage();

    // --- 动作生命周期（VSCode `ActionBar` 接管面）---
    // 页内按钮的 QAction 由本部件持有并登记：就地改图标/文字、按 id 触发、
    // 触发计数（测试口径）、下拉菜单来源都归这里，绑定器只做转发。
    using ActionMenuProvider = std::function<QMenu *(const QString &actionId)>;

    void setActionMenuProvider(ActionMenuProvider provider) { m_actionMenuProvider = std::move(provider); }
    QMenu *actionMenu(const QString &actionId) const
    {
        return m_actionMenuProvider ? m_actionMenuProvider(actionId) : nullptr;
    }

    void registerAction(const QString &actionId, QAction *action) { m_actionById.insert(actionId, action); }
    QAction *action(const QString &actionId) const { return m_actionById.value(actionId, nullptr); }
    void clearActions() { m_actionById.clear(); }
    void bumpTrigger(const QString &actionId) { m_actionTriggers[actionId]++; }
    int triggerCount(const QString &actionId) const { return m_actionTriggers.value(actionId, 0); }
    int actionTriggerCount(const QString &actionId) const;
    // 按 id 触发（命令面板与 ribbon 共用同一条意图路径）。
    bool triggerAction(const QString &actionId);
    // 动作 id -> 就地改图标/文字（布局组大按钮在选出 m×n 后回写"实际分格"）。
    void updateActionStyle(const QString &actionId, const QIcon &icon, const QString &text);
    // 把切换态按钮的勾选态按命令声明的真实状态重新对齐（对位基准菜单项 checked 求值）。
    // 分派后、重建后、切页后各调一次：按钮只反映状态，不自己记状态。
    void syncCheckedActions();
    // 把按钮 enabled 按命令声明的前置状态重新对齐；禁用时 tooltip 带 disabledReason。
    // 与 syncCheckedActions 同一批时机调用。
    void syncEnabledActions();
    // 一次把勾选态与可用态都按真实状态重新求值（分派后、聚焦变化后调用）。
    // 对位基准菜单项在上下文变化时重算 checked/enabled：壳只回写，不缓存状态。
    void updateMenus();

protected:
    QWidget *createContent(QWidget *parent) override;

private:
    void rebuild();
    QList<nextpilot::plotscope::workbench::RibbonPageDescriptor> ribbonPages() const;
    QList<nextpilot::plotscope::workbench::RibbonGroupDescriptor> ribbonGroupsOf(const QString &pageId) const;
    // 标题栏右侧 Layout Controls：三个显隐开关 + 一个布局下拉（幂等）。
    void installLayoutControls();
    // 把三个开关的按下态按真实显隐重算（updateMenus 时跟随调用）。
    void syncLayoutControls();

    // 借用，宿主 QMainWindow 拥有；QPointer 在宿主析构时自动置空，杜绝 use-after-free。
    QPointer<SARibbonBar> m_bar;
    int m_currentPage = 0;
    int m_pendingPage = -1;
    // 重建期间暂存的当前页 id；只在 rebuild() 内有效，不进持久化快照。
    QString m_areaToRestoreAfterRebuild;
    QStringList m_lastVisiblePages;
    std::function<bool(const QString &)> m_whenEval;
    // 借用
    nextpilot::plotscope::workbench::MenuRegistry *m_menus = nullptr;       // 借用
    nextpilot::plotscope::commands::CommandsRegistry *m_commands = nullptr; // 借用：命令元数据
    CommandDispatcher m_dispatch;
    // 对位基准 ActionBar：有状态动作栏容器，持有本页所有 QAction 视图项；
    // m_actionById 是它的 id 索引（基准 viewItems 按 id 查找），两者指向同一批 QAction。
    base::ActionBar m_actionBar;
    QHash<QString, QAction *> m_actionById; // actionId -> 已建动作（m_actionBar 账本的 id 视图）
    QHash<QString, int> m_actionTriggers;   // actionId -> 触发次数
    // 切换态按钮（actionId -> 命令声明的真实状态来源）：重建时填，分派/切页后据此回写。
    QHash<QString, std::function<bool()>> m_checkedStateById;
    // 可执行态按钮（actionId -> 命令声明的前置状态 + 禁用原因）：重建时填，同上时机回写。
    QHash<QString, std::function<bool()>> m_enabledStateById;
    QHash<QString, QString> m_disabledReasonById;
    QHash<QString, QString> m_baseToolTipById; // 未禁用时的 tooltip 原文，恢复用
    ActionMenuProvider m_actionMenuProvider;   // 下拉菜单来源（可为空）

    // 标题栏右侧 Layout Controls（装一次，不随 rebuild 销毁）：
    // partKey -> 开关 QToolButton（partKey = Sidebar / Panel / AuxiliaryBar）。
    // QPointer：按钮挂 SARibbon 系统按钮栏下，窗口 hide→focusChanged 会回调
    // syncLayoutControls；SARibbon 布局重排可能销毁按钮，裸指针在回访时悬垂
    // （offscreen 探针实测 SIGSEGV in QAbstractButton::isChecked）。
    QHash<QString, QPointer<QToolButton>> m_layoutToggles;
    LayoutVisibilityProvider m_layoutVisibility;
    // 布局控件所在按钮组：SARibbon 系统按钮栏自带的 SASystemButtonGroup（最小化按钮左侧）。
    // 按钮直接 addWidget 进去，与最小/最大/关闭同一行、同高——不再用事件过滤器挪位置。
    QPointer<SARibbonButtonGroupWidget> m_layoutGroup;
};

// ==================== 标题栏可拖拽区命中（对位基准同文件 titlebarPart.ts:261 dragRegion） ====================
// Linux 标题栏拖拽区命中判定（纯函数，供单测）。
//
// 背景（拖拽贴边分屏）：Linux 上 WM 的拖到屏幕边缘出半屏预览（Mutter/KWin 的
// tiling），只对"WM 接管的拖动"生效。SAFramelessHelper 的模拟拖拽用
// QWidget::move() 让窗口跟手，WM 不知道窗口在被拖动，贴边分屏永远不触发。
// 所以标题栏左键按下时要走 QWindow::startSystemMove() 把拖动还给 WM。
//
// 本函数判定"按下点是否属于标题栏可拖区"，口径对位 saribbon Windows 路径
// nativeEvent 的 HTCAPTION 判定（SARibbonMainWindow.cpp SA::isTitleBarDragArea）：
//   - 只看窗口顶部 titleHeight 高的标题带；
//   - 排除带内可交互控件（系统按钮组、快速访问栏、tab 栏、应用按钮、标题图标），
//     它们要保持正常接收鼠标事件；
//   - 全屏时命中失败（WM 拖全屏窗口无意义）；
//   - 最大化时允许命中：系统拖动最大化窗口（拖拽还原）是 GNOME/KWin 的标准行为，
//     与 Windows 版"最大化不返回 HTCAPTION"刻意不同——Linux 版把语义交给 WM。
//
// 不放进 3rdparty（vendored SARibbon 不动）；与 locale 无关、可单测，故留在本部件。

// localPos：主窗口本地逻辑坐标；windowRect：主窗口 rect()；
// titleHeight：标题带高（ribbonBar()->titleBarHeight()，<=0 直接不命中）；
// excludedRects：窗口本地坐标的可交互控件矩形；fullScreen：窗口是否全屏。
inline bool hitTitleBarDragRegion(const QPoint &localPos, const QRect &windowRect, int titleHeight,
                                  const QList<QRect> &excludedRects, bool fullScreen)
{
    if (fullScreen || titleHeight <= 0 || !windowRect.contains(localPos))
        return false;
    const QRect titleBarRect(windowRect.left(), windowRect.top(), windowRect.width(), titleHeight);
    if (!titleBarRect.contains(localPos))
        return false;
    for (const QRect &r : excludedRects)
    {
        if (r.isValid() && r.contains(localPos))
            return false;
    }
    return true;
}

} // namespace nextpilot::plotscope::workbench
