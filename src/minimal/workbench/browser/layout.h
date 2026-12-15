#pragma once

#include "editor/common/core/2d/dimension.h"
#include "product.h"
#include "workbench/common/editor/editorInput.h"
#include "workbench/common/views.h"

#include <QAction>
#include <QColor>
#include <QByteArray>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QPointer>
#include <QRect>
#include <QString>

#include <functional>
#include <optional>

class QMainWindow;
class QWidget;

namespace ads {
class CDockAreaWidget;
class CDockManager;
class CDockSplitter;
class CDockWidget;
}

namespace nextpilot::plotscope::workbench {

using base::IDimension;

class EditorPart;
class ILanguageService;
class IThemeService;
class DatatypesRegistry;
class PanelPart;
class Part;
class StatusbarPart;

// 布局（VSCode `src/vs/workbench/browser/layout.ts`）。
//
// 持 ADS 停靠体系（它就是本仓的 Grid）、各区域登记表与页签定位表；
// 职责：Part 登记 + 整体 IDimension 分发 + 区域尺寸记录。
class Layout
{
public:
    // --- 停靠体系（ADS）生命周期 ---
    //
    // 本类是 ADS 的唯一持有者（VSCode 里对应 Grid 的网格图 + Part 摆放）。
    // ensureDock 懒建：ADS 构造时按静态 flag 决定行为，故 flag 必须先设；
    // 建好后装编辑器区、记下内建样式表、补应用早到的主题缓存。
    void ensureDock(QMainWindow *window, EditorPart *editor);
    // 视图/编辑器控件的 parent：ADS 容器本体（未建时先建）。
    QWidget *dockHost(QMainWindow *window, EditorPart *editor);
    // 停靠区换肤：以 ADS 内建表为底叠 token 化样式；dock 未建时只缓存。
    void applyDockTheme(const IThemeService &theme);
    void applyProportions(EditorPart *editor);
    QByteArray saveState() const;
    bool restoreState(const QByteArray &state);
    // 布局健康校验：中央编辑器页签不得与区域面板（sidebar/panel/auxiliaryBar）
    // 混进同一个 dock area。历史坏快照会把编辑器 tab 塞进底部面板组，恢复后
    // 表现为"编辑器跑到下半部、上半部是空占位"——保存前拦下它，避免固化错乱。
    bool isDockLayoutHealthy() const;
    // 区域页签归位：按声明把左栏/底部/辅助栏的页签放回各自那一侧（贴编辑器区）。
    // 只用于"坏快照已把区域页签还原到中央列"的修复路径；返回是否真的动过布局。
    bool rehomeRegionDocks();
    QJsonObject geometrySnapshot(QMainWindow *window, EditorPart *editor, StatusbarPart *statusbar) const;
    // 把某个 dock 的内容真正切到前台（绕开 ADS setCurrentIndex 的早退路径）。
    static void activateDock(ads::CDockWidget *dock);

    // 按声明把内容停靠到区域（同区重复停靠并成页签）。
    // icon 是图标名（:/icons/<name>.svg）；pageKey 是该页签的稳定键（面板类型 id）。
    void addDock(nextpilot::plotscope::workbench::ViewContainerLocation location, const QString &title,
                 QWidget *content, const QString &icon = QString(), const QString &pageKey = QString());
    // 中央区内容（画布/编辑器）：首个替换占位，之后并成页签。
    // 中央区内容：groupIndex < 0 落激活组；显式传组下标则落到指定组（该组不存在时按激活组）。
    void setCentralContent(QWidget *content, const QString &title = QString(), const QString &icon = QString(),
                           int groupIndex = -1, const nextpilot::plotscope::workbench::EditorInputPtr &input = nullptr);

    // 页签标题栏动作来源（ViewPane 提供，工作台注入；空则不加标题动作）。
    using TitleActionsProvider = std::function<QList<QAction *>(QWidget *, const QString &)>;
    void setTitleActionsProvider(TitleActionsProvider provider) { m_titleActions = std::move(provider); }
    // dock 建好后的工作台装配钩子（Workbench 把 ActivityBarCompositeBar 与停靠容器拼成通栏）。
    void setDockCreatedHandler(std::function<void()> handler) { m_dockCreated = std::move(handler); }

    // 区域 -> ADS 停靠方位。
    static int areaFor(nextpilot::plotscope::workbench::ViewContainerLocation location);

    // --- 页签（视图页）定位与显隐 ---
    ads::CDockWidget *pageDock(const QString &pageKey) const;
    // 移除某视图页签（owner 卸载路径）：同步清 dock 簿记，再交给 ADS 销毁。
    bool removeDock(const QString &pageKey);
    // 只切该页显隐（浮动页先收回原停靠区）；是否要联动 Activity 归调用方。
    bool setPageVisible(const QString &pageKey, bool visible);
    // 单页口径：页签未关闭即"显示"（ADS 只对当前页签 isVisible 为真）。
    bool isPageVisible(const QString &pageKey) const;
    QString pageTitle(const QString &pageKey) const;
    // 聚焦：按内容控件或按区域+标题找页签并置前。
    bool focusPanel(QWidget *panel);
    bool focusByTitle(nextpilot::plotscope::workbench::ViewContainerLocation location, const QString &title);
    // 按视图 id 聚焦（启动默认面板走 defaultPanels[].viewId，不按业务标题猜）。
    bool focusByViewId(const QString &viewId);

    // 对位基准 getSideBarPosition / MoveSidebar{Left,Right}Action（layoutActions.ts:123/131）：
    // 主侧栏（Primary Side Bar）整体在左/右 dock 区之间搬移。已在目标侧是幂等空操作。
    // 返回 false 表示未发生搬移（空侧栏或 ADS 搬移失败）。
    bool moveSidebar(bool toLeft);
    bool isSidebarRight() const { return m_sidebarRight; }

    // QPointer：ADS 在 restoreState()/布局重建时会 deleteLater() 整棵 area 树，
    // 裸指针缓存会悬垂；QPointer 在对象销毁时自动置 null，addDock 据此重建 area。
    using AreaMap = QHash<nextpilot::plotscope::workbench::ViewContainerLocation, QPointer<ads::CDockAreaWidget>>;
    using PanelMap = QHash<nextpilot::plotscope::workbench::ViewContainerLocation, ads::CDockWidget *>;
    using DockListMap = QHash<nextpilot::plotscope::workbench::ViewContainerLocation, QList<ads::CDockWidget *>>;

    Layout();
    ~Layout();

    // 文件图标 languageIds 兜底层（对位 getIconClasses 的 languageService 参数）：
    // 由 Workbench 装配注入；空时图标只走文件名/扩展名层（headless/单测）。
    void setLanguageService(const ILanguageService *languages) { m_languages = languages; }
    // 数据格式注册表（contributes.datatypes 汇总，仓内扩展点）：文件图标第 4 层兜底，
    // 数据格式（.ulg/.mdf4/...）不是语言，不进 ILanguageService。
    void setDatatypes(const DatatypesRegistry *datatypes) { m_datatypes = datatypes; }

    void registerPart(Part *part);
    bool unregisterPart(const QString &id);
    int partCount() const { return int(m_parts.size()); }
    Part *part(const QString &id) const;

    // 区域尺寸记录：默认值 + 显式设置（各 Part 读取）。
    IDimension regionSize(nextpilot::plotscope::workbench::ViewContainerLocation location) const;
    void setRegionSize(nextpilot::plotscope::workbench::ViewContainerLocation location, const IDimension &size);

    // 整体尺寸变化：记录后逐 Part 分发。
    void layout(const IDimension &dimension);
    IDimension size() const { return m_size; }

    // --- 停靠体系（ADS）：工作台内唯一持有者，Part/绑定器只借用 ---
    ads::CDockManager *dock() const { return m_dock; }
    void setDock(ads::CDockManager *dock) { m_dock = dock; }
    QString adsBaseQss() const { return m_adsBaseQss; }
    void setAdsBaseQss(const QString &qss) { m_adsBaseQss = qss; }
    QString dockQss() const { return m_dockQss; }
    void setDockQss(const QString &qss) { m_dockQss = qss; }

    AreaMap &lastArea() { return m_lastArea; }
    PanelMap &panels() { return m_panels; }
    DockListMap &docksByArea() { return m_docksByArea; }
    QHash<QString, ads::CDockWidget *> &dockByKey() { return m_dockByKey; }
    QHash<QWidget *, ads::CDockWidget *> &dockByWidget() { return m_dockByWidget; }
    int &dockSeq() { return m_dockSeq; }
    // 首帧按比例收窄一次就够：是否已做过归布局，不归绑定器。
    bool &proportionsApplied() { return m_proportionsApplied; }
    // 产品默认面板放置表（区域 + 视图 id）：区域登记表的一部分。
    QList<nextpilot::plotscope::product::ProductPanelPlacement> &placements() { return m_placements; }
    void setPlacements(const QList<nextpilot::plotscope::product::ProductPanelPlacement> &placements)
    {
        m_placements = placements;
    }

private:
    // 给停靠区打"所属区域"对象名，供 dock QSS 按区域取底色（VSCode 是每个 part
    // 各自持有背景色 token，Qt 侧用对象名把这条 area 对应回 region）。
    static void tagDockAreaRegion(ads::CDockAreaWidget *area,
                                  nextpilot::plotscope::workbench::ViewContainerLocation location);
    // 给停靠页签打"所属区域"动态属性：QSS 按属把该区域的底色发给它里面的视图，
    // 视图自己不另带画布底色（VSCode 是每个 part 持有背景色 token）。
    static void tagDockRegion(ads::CDockWidget *dock, nextpilot::plotscope::workbench::ViewContainerLocation location);
    // 根横向分割器（Sidebar | 编辑器 | AuxiliaryBar）：打开/关闭底部面板时
    // 以它做尺寸护栏，避免 ADS 重算把左右栏宽度改掉。
    ads::CDockSplitter *rootHorizontalSplitter() const;
    // 停靠归属守卫：编辑器页签只能待在编辑器组，侧栏/面板视图不许进编辑器组。
    void installDockPlacementGuards();

    QList<Part *> m_parts;
    QHash<int, IDimension> m_regionSizes;
    IDimension m_size;

    ads::CDockManager *m_dock = nullptr;
    // ADS 构造时装上的内建样式表：换肤时以它为底再叠停靠区样式。
    QString m_adsBaseQss;
    // 本部件按 token 生成的停靠区页签样式（早于 CDockManager 创建时要缓存）。
    QString m_dockQss;
    AreaMap m_lastArea;        // location -> 该侧最后一个 DockArea
    PanelMap m_panels;         // location -> 该侧主 dock
    DockListMap m_docksByArea; // location -> 全部页签（按放置顺序）
    // 对位基准 config.workbench.sideBar.location 的运行时真源（默认 left）。
    bool m_sidebarRight = false;
    // pageKey（面板类型 id）-> dock 页签：视图页逐页开关按钮的定位表。
    QHash<QString, ads::CDockWidget *> m_dockByKey;
    // 面板内容 widget -> 持有它的 dock 页签（raisePanel 置前用）。
    QHash<QWidget *, ads::CDockWidget *> m_dockByWidget;
    int m_dockSeq = 0; // dock objectName 消歧序号
    // 侧栏/面板视图上一次所在的停靠区：被拖进编辑器组时按它退回。
    bool m_bouncingDock = false; // 守卫回弹重入保护（回弹本身会再触发 dockWidgetAdded）
    bool m_proportionsApplied = false;
    QMainWindow *m_window = nullptr;                // 借用（宿主窗口）
    EditorPart *m_editor = nullptr;                 // 借用（编辑器区，中央 dock 的参照）
    const ILanguageService *m_languages = nullptr;  // 文件图标 languageIds 兜底层（借用）
    const DatatypesRegistry *m_datatypes = nullptr; // 文件图标 datatype 兜底层（借用）
    TitleActionsProvider m_titleActions;
    std::function<void()> m_dockCreated;
    QList<nextpilot::plotscope::product::ProductPanelPlacement> m_placements;
};

// ==================== 窗口外框取色（对位基准同文件 layout.ts:780 updateWindowBorder） ====================

// 窗口 1px 外沿描边的取色判定（[B4c] 浅色主题下无边框窗口与周围白背景无边界）。
//
// 基准对位 VSCode 1.148 layout.ts:795-820 的 updateWindowBorder：
//   - fullscreen 永不画；
//   - 激活窗口用 window.activeBorder、失焦用 window.inactiveBorder；
//   - "If the inactive color is missing, fallback to the active one"；
//   - 两 token 都缺省 → 无边框（基准 light/dark 默认 null 的行为）。
//
// 为什么本仓需要补默认色（基准默认 null 我们不能照抄）：基准的 null 前提是
// Windows/macOS 上有 DWM/原生窗口描边兜底；本仓 Workbench 是 Qt frameless
// （SARibbon UseRibbonFrame，无 DWM 等效层），浅色主题下整窗白色与桌面背景
// 融合，窗口范围分辨不出。token 默认值在 miscColors 补 #c8c8c8/#444444。
//
// 返回 std::nullopt 表示不画边框。
inline std::optional<QColor> windowBorderColor(bool fullscreen, bool windowActive, const QColor &activeBorder,
                                               const QColor &inactiveBorder)
{
    if (fullscreen)
        return std::nullopt;
    if (windowActive)
        return activeBorder.isValid() ? std::optional<QColor>(activeBorder) : std::nullopt;
    if (inactiveBorder.isValid())
        return inactiveBorder;
    return activeBorder.isValid() ? std::optional<QColor>(activeBorder) : std::nullopt;
}

// ==================== 窗口边框 resize 命中（基准由 OS 原生 frame 承担，Qt frameless 自算） ====================

// 窗口可调整尺寸的命中边：去掉 Win32 HT* 的平台耦合，只表达几何命中结果，
// 便于跨平台单测。语义与 Win32 WM_NCHITTEST 的 HTTOP/HTBOTTOM/HTLEFT/HTRIGHT
// 及四角，以及 SARibbon framelesshelper 的 edge 判定一一对应。
enum class ResizeEdge
{
    None,
    Top,
    Bottom,
    Left,
    Right,
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight,
};

// 纯几何命中判定：给定鼠标的**屏幕坐标**、窗口**外缘矩形**（同为屏幕坐标，
// 即 Win32 GetWindowRect 的语义）、四边命中带宽（像素）、是否最大化/全屏，
// 返回应触发的 resize 边。
//
// 为什么用屏幕坐标 + 窗口外缘（而非 client 坐标 + QWidget::rect()）：
//   开 WS_THICKFRAME 后，SARibbon 的 WM_NCCALCSIZE 只恢复 top，左右下三边的
//   客户区是缩进的（不含 resize 边框）。若用 ScreenToClient + rect()，真正的
//   resize 手柄落在客户区之外会被漏判，而客户区内缘反被错认成手柄、干扰 dock
//   边缘的正常点击。窗口外缘（GetWindowRect）才与 WM_NCHITTEST 的 lParam 屏幕
//   坐标同域、且精确覆盖 resize 手柄区——这是 QWK/Windows frameless 的标准口径。
//
// windowRect 用 Qt QRect 闭区间语义构造：QRect(left, top, wr.right-wr.left, ...)，
// 其 right()/bottom() 是最右/最下那个像素（= Win32 RECT 的 right/bottom - 1）。
// 命中带（等价于 PR497 的 x >= wr.right-border，左右/上下各 border 个像素）：
//   left:  x <  windowRect.left + border；right:  x >  windowRect.right  - border；
//   top:   y <  windowRect.top + border； bottom: y >  windowRect.bottom - border。
// 四角优先于四边；最大化/全屏恒返回 None（此时系统 resize 手柄在屏外、不可 resize）。
inline ResizeEdge hitTestResizeBorder(const QPoint &screenPos, const QRect &windowRect, int borderWidth,
                                      bool maximizedOrFullscreen)
{
    if (maximizedOrFullscreen || borderWidth <= 0 || !windowRect.isValid())
        return ResizeEdge::None;

    const bool onLeft = screenPos.x() < windowRect.left() + borderWidth;
    const bool onRight = screenPos.x() > windowRect.right() - borderWidth;
    const bool onTop = screenPos.y() < windowRect.top() + borderWidth;
    const bool onBottom = screenPos.y() > windowRect.bottom() - borderWidth;

    if (onTop && onLeft)
        return ResizeEdge::TopLeft;
    if (onTop && onRight)
        return ResizeEdge::TopRight;
    if (onBottom && onLeft)
        return ResizeEdge::BottomLeft;
    if (onBottom && onRight)
        return ResizeEdge::BottomRight;
    if (onLeft)
        return ResizeEdge::Left;
    if (onRight)
        return ResizeEdge::Right;
    if (onTop)
        return ResizeEdge::Top;
    if (onBottom)
        return ResizeEdge::Bottom;
    return ResizeEdge::None;
}

} // namespace nextpilot::plotscope::workbench
