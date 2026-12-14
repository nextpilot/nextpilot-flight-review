#include "workbench/browser/layout.h"

#include "workbench/browser/part.h"

#include "parts/activitybar/activitybarPart.h"
#include "parts/editor/editorPart.h"
#include "parts/panel/panelPart.h"
#include "parts/statusbar/statusbarPart.h"

#include "workbench/common/views.h"
#include "platform/theme/common/themeService.h"

// ADS（vendored）：用相对路径引入，避开与本目录同名文件的歧义。
#include "../../../3rdparty/ads/src/DockAreaWidget.h"
#include "../../../3rdparty/ads/src/DockManager.h"
#include "../../../3rdparty/ads/src/DockSplitter.h"
#include "../../../3rdparty/ads/src/DockWidget.h"
#include "../../../3rdparty/ads/src/DockWidgetTab.h"

#include <QMainWindow>
#include <QFile>
#include <QIcon>
#include "workbench/services/themes/browser/workbenchThemeService.h"
#include <QJsonObject>
#include <QStatusBar>
#include <QSplitter>
#include <QTimer>
#include <QStackedWidget>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {
// ViewContainerLocation -> ADS 停靠方位。
ads::DockWidgetArea adsAreaFor(nextpilot::plotscope::workbench::ViewContainerLocation location)
{
    using nextpilot::plotscope::workbench::ViewContainerLocation;
    switch (location)
    {
        case ViewContainerLocation::AuxiliaryBar: return ads::RightDockWidgetArea;
        case ViewContainerLocation::Panel: return ads::BottomDockWidgetArea;
        case ViewContainerLocation::Sidebar: return ads::LeftDockWidgetArea;
    }
    return ads::NoDockWidgetArea;
}

// 图标名 -> QIcon（资源由外壳统一管理 :/icons/<name>.svg；缺失静默给空图标）。
// 普通 ThemeIcon 按 color token 着色，避免深色主题下复用浅色主题的硬编码灰（[W5]）。
// `filetype:<resource>` 是文件类型图标通道（对位 VSCode setResource 套文件图标主题）：
// Seti 图标自带 light/dark 官方配色，走 fileIconFor 保留原色，不参与单色重着色。
// languages 非 null 时启用 languageIds 兜底层（对位 getIconClasses 的 languageService 参数）。
QIcon iconFor(const QString &name, const ILanguageService *languages = nullptr,
              const DatatypesRegistry *datatypes = nullptr)
{
    static const QString kFileTypePrefix = QStringLiteral("filetype:");
    if (name.startsWith(kFileTypePrefix))
        return WorkbenchThemeService::fileIconFor(name.mid(kFileTypePrefix.size()), languages, {}, datatypes);
    return WorkbenchThemeService::iconFor({name});
}

// 找到某个 area 在指定分割器里的**直接子控件**（ADS 会把 area 再包一层 CDockSplitter）。
QWidget *childOfSplitter(QWidget *widget, QSplitter *splitter)
{
    if (!widget || !splitter)
        return nullptr;
    QWidget *cur = widget;
    while (cur && cur->parentWidget() != splitter)
        cur = cur->parentWidget();
    return (cur && cur->parentWidget() == splitter) ? cur : nullptr;
}

QJsonObject rectInWindow(QWidget *widget, QWidget *window)
{
    QJsonObject out;
    if (!widget || !window)
        return out;
    const QPoint origin = widget->mapTo(window, QPoint(0, 0));
    out.insert(QStringLiteral("x"), origin.x());
    out.insert(QStringLiteral("y"), origin.y());
    out.insert(QStringLiteral("w"), widget->width());
    out.insert(QStringLiteral("h"), widget->height());
    return out;
}

// 初始区域尺寸：左栏 240（VSCode 默认侧栏宽度），其余 0=由 ADS 决定。
IDimension defaultRegionSize(nextpilot::plotscope::workbench::ViewContainerLocation location)
{
    switch (location)
    {
        case nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar: return IDimension{240, 0};
        default: return IDimension{0, 0};
    }
}
} // namespace

Layout::Layout() = default;
Layout::~Layout() = default;

void Layout::registerPart(Part *part)
{
    if (!part || m_parts.contains(part))
        return;
    m_parts.append(part);
}

bool Layout::unregisterPart(const QString &id)
{
    for (int i = 0; i < m_parts.size(); ++i)
    {
        if (m_parts.at(i)->id() == id)
        {
            m_parts.removeAt(i);
            return true;
        }
    }
    return false;
}

Part *Layout::part(const QString &id) const
{
    for (Part *p : m_parts)
        if (p->id() == id)
            return p;
    return nullptr;
}

IDimension Layout::regionSize(nextpilot::plotscope::workbench::ViewContainerLocation location) const
{
    return m_regionSizes.value(int(location), defaultRegionSize(location));
}

void Layout::setRegionSize(nextpilot::plotscope::workbench::ViewContainerLocation location, const IDimension &size)
{
    m_regionSizes.insert(int(location), size);
}

void Layout::layout(const IDimension &dimension)
{
    m_size = dimension;
    for (Part *p : m_parts)
        p->layout(dimension);
}

int Layout::areaFor(nextpilot::plotscope::workbench::ViewContainerLocation location)
{
    using nextpilot::plotscope::workbench::ViewContainerLocation;
    switch (location)
    {
        case ViewContainerLocation::AuxiliaryBar: return int(ads::RightDockWidgetArea);
        case ViewContainerLocation::Panel: return int(ads::BottomDockWidgetArea);
        case ViewContainerLocation::Sidebar: return int(ads::LeftDockWidgetArea);
    }
    return int(ads::NoDockWidgetArea);
}

void Layout::ensureDock(QMainWindow *window, EditorPart *editor)
{
    if (m_dock)
        return;

    // ADS 在构造时按静态 flag 决定行为，必须先行设置。
    ads::CDockManager::setConfigFlag(ads::CDockManager::FocusHighlighting);
    // 关掉"整组关闭"按钮：ADS 的 DefaultDockAreaButtons 带 DockAreaHasCloseButton，
    // 每个停靠区右上角因此都有一个 ×，点了走 CDockAreaWidget::closeArea() 关掉整组。
    // 对位 VSCode：编辑器区不可关闭，侧栏/面板/辅助栏的标题栏也没有整区 ×——显隐由
    // 命令承载（workbench.action.toggleSidebarVisibility / togglePanel / toggleAuxiliaryBar，
    // 以及 Ribbon 视图页的勾选项），不靠标题栏按钮。
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaHasCloseButton, false);
    // 页签 ×：只长在**当前页签**上（ActiveTabHasCloseButton），且只有页签自身可关闭时才
    // 真显示（ADS 的 updateCloseButtonVisibility：Closable && (active && ActiveTab)）。
    // 于是"× 只出现在编辑器页签"由特性而不是位置决定：编辑器页签 Closable=true，
    // 侧栏/面板/辅助栏视图 Closable=false（见 ActivitybarPart::applyDockFeatures）。
    // AllTabsHaveCloseButton 保持关：非当前页签不长 ×，对位 VSCode 标签栏。
    // 中键关页签给鼠标留一条口子（对位 VSCode 标签页的中键关闭）。
    ads::CDockManager::setConfigFlag(ads::CDockManager::ActiveTabHasCloseButton);
    ads::CDockManager::setConfigFlag(ads::CDockManager::AllTabsHaveCloseButton, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::MiddleMouseButtonClosesTab);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaDynamicTabsMenuButtonVisibility);
    // 标题栏右侧按钮对齐 VSCode：VSCode 停靠区/编辑器标签栏右侧只有页签列表（...）、
    // 当前页签 × 与视图动作，没有 ADS 默认的"浮起 / 钉住 / 最小化"。
    //   · 浮起（UndockButton）：关掉；浮动能力保留（拖出标签页 = VSCode "移到新窗口"）。
    //   · 钉住与最小化（AutoHide / Minimize）：整套关掉，避免把区域收进自动隐藏容器。
    // 中央区本来就已逐个 dock 关掉 Pinnable/Floatable 的由各 dock 特性决定，这里收的是
    // 标题栏全局按钮开关，两者不冲突。
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaHasUndockButton, false);
    // 关掉自动隐藏整套（钉住按钮 + 自动隐藏条 + 最小化按钮都是它的派生 UI）。
    ads::CDockManager::setAutoHideConfigFlags(ads::CDockManager::AutoHideFlags());
    ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize);
    // 关掉"双击标题栏/页签即脱开成浮窗"：DoubleClickUndocksWidget 在 ADS 的
    // DefaultConfigFlags 里是默认开，双击稍偏就成了悬浮窗，随后恢复写盘还会把
    // 布局改形（用户报"dock 稍微操作下就乱了"）。浮动只靠拖出标签页（对位 VSCode
    // "移到新窗口"），标题栏浮起按钮已按 VSCode 口径关掉，双击一律不作数。
    ads::CDockManager::setConfigFlag(ads::CDockManager::DoubleClickUndocksWidget, false);
    m_window = window;
    m_editor = editor;
    setDock(new ads::CDockManager(window));
    // 固定色彩方案，**不跟随应用 palette**：ADS 的 DockManager 在 ApplicationPaletteChange
    // 事件上、且 ColorSchemeMode == FollowPalette 时会重新 loadStylesheet()，把内建
    // palette 表整份装回，我们的 token 表被无声顶掉（现象：用一会儿页签条又变回灰白）。
    // 换肤只该由 WorkbenchThemeService 的信号驱动 applyDockTheme 重算 token 表。
    // 用 Light 而非 Dark：本应用是浅色主题，ADS 的 Dark 会给页签关闭按钮装白色 ×
    // （close-button_dark.svg fill:#ffffff），画在浅色页签底上等于隐身；Light 用黑色 ×，
    // 对位 VSCode 当前页签右侧可见的关闭按钮。Light/Dark 同样不跟随 palette。
    m_dock->setColorSchemeMode(ads::CDockManager::ColorSchemeMode::Light);
    if (editor)
        editor->attach(m_dock);
    installDockPlacementGuards();
    // 保留 ADS 构造时装上的内建样式表：换肤时以它为底再叠停靠区样式。
    // （内建表里有 ADS 必需的图标 url 规则，整体替换会把关闭/浮动按钮图标弄丢。）
    m_adsBaseQss = m_dock->styleSheet();
    // 换肤信号早于本函数时（m_dock 还不存在），applyDockTheme 只把样式缓存下来；
    // 这里建完立刻补应用，保证第一帧就是统一外观。
    if (!m_dockQss.isEmpty())
        m_dock->setStyleSheet(m_adsBaseQss + m_dockQss);
    // 停靠容器刚建好：交给 Workbench 拼装（ActivityBarCompositeBar | dock 通栏）。
    if (m_dockCreated)
        m_dockCreated();
}

QWidget *Layout::dockHost(QMainWindow *window, EditorPart *editor)
{
    ensureDock(window, editor);
    return m_dock;
}

static bool areaHasRegionView(const ads::CDockAreaWidget *area)
{
    // 侧栏/面板视图由 Layout::tagDockRegion 打上 psRegion 属性；编辑器页签没有该属性。
    if (!area)
        return false;
    for (ads::CDockWidget *dock : area->dockWidgets())
        if (dock && dock->property("psRegion").isValid())
            return true;
    return false;
}

void Layout::installDockPlacementGuards()
{
    // 为什么用"事后回弹"而不是配置 ADS：vendored ADS 只提供停靠区级的
    // CDockAreaWidget::setAllowedAreas，没有按页签禁止落位的接口；拖拽时目标区
    // 的 allowedAreas 会被当成"可接收的落点"（DockArea 只允许 Center 时，侧栏视图
    // 反而正好能从中央落下）。要拦住"侧栏/面板视图拖进编辑器区、编辑器页签拖到侧栏"，
    // 只能在 dockWidgetAdded 里按归属把页签搬回原处。
    if (!m_dock || !m_editor)
        return;
    QObject::connect(m_dock, &ads::CDockManager::dockWidgetAdded, m_dock, [this](ads::CDockWidget *dock) {
        if (!dock || m_bouncingDock)
            return;
        ads::CDockAreaWidget *area = dock->dockAreaWidget();
        if (!area)
            return;
        const bool editorArea = m_editor->isEditorArea(area);
        const bool editorDock = m_editor->isEditorDock(dock);
        // 编辑器页签落进侧栏/面板区（区内有 psRegion 标记的视图）：对位 VSCode——侧栏与
        // 面板是独立 part，根本不接编辑器页签。这里排队搬回中央区，由 EditorPart 按活树
        // 重新绑组；不搬回"原组"是因为原组 area 可能已随这次搬动被 ADS 连根摘掉。
        if (editorDock && !editorArea && areaHasRegionView(area))
        {
            const QPointer<ads::CDockWidget> guarded(dock);
            QTimer::singleShot(0, m_dock, [this, guarded]() {
                ads::CDockWidget *target = guarded.data();
                if (!target)
                    return;
                ads::CDockAreaWidget *now = target->dockAreaWidget();
                if (now && m_editor->isEditorArea(now))
                    return; // 已被别处搬回编辑器组
                m_bouncingDock = true;
                m_dock->addDockWidget(ads::CenterDockWidgetArea, target);
                m_bouncingDock = false;
            });
            return;
        }
        if (!editorArea || editorDock)
            return; // 编辑器页签在编辑器组：合法；编辑器页签在中央新组由 EditorPart 自己绑组
        // 回弹要排队到本次停靠动作结束之后再动树：dockWidgetAdded 是 ADS 改树
        // 中途发出的，就地再调 addDockWidgetTabToArea 会对同一棵树重入（实测崩溃）。
        const QPointer<ads::CDockWidget> guarded(dock);
        QTimer::singleShot(0, m_dock, [this, guarded]() {
            ads::CDockWidget *target = guarded.data();
            if (!target || m_bouncingDock)
                return;
            ads::CDockAreaWidget *now = target->dockAreaWidget();
            if (!now || m_editor->isEditorDock(target) || !m_editor->isEditorArea(now))
                return;
            m_bouncingDock = true;
            // 侧栏/面板视图被拖进编辑器组：按它注册的归属退回对应侧区。
            for (auto it = m_docksByArea.constBegin(); it != m_docksByArea.constEnd(); ++it)
            {
                if (!it.value().contains(target))
                    continue;
                if (auto *back = m_lastArea.value(it.key()).data())
                    m_dock->addDockWidgetTabToArea(target, back);
                else
                    m_dock->addDockWidget(adsAreaFor(it.key()), target);
                break;
            }
            m_bouncingDock = false;
        });
    });
}

void Layout::applyDockTheme(const nextpilot::plotscope::workbench::IThemeService &theme)
{
    const QString panel = theme.color(QStringLiteral("editor.background")).name();
    const QString sideBarBg = theme.color(QStringLiteral("sideBar.background")).name();
    const QString panelBg = theme.color(QStringLiteral("panel.background")).name();
    const QString tabsBg = theme.color(QStringLiteral("editorGroupHeader.tabsBackground")).name();
    const QString groupBorder = theme.color(QStringLiteral("editorGroup.border")).name();
    const QString tabBorder = theme.color(QStringLiteral("tab.border")).name();
    const QString activeTabBorder = theme.color(QStringLiteral("tab.selectedBorderTop")).name();
    const QString textMuted = theme.color(QStringLiteral("disabledForeground")).name();
    const QString text = theme.color(QStringLiteral("foreground")).name();
    // ADS 自带 default_linux.css 用 palette 画容器与页签，与 token 面板底色不同源。
    // 这里按 token 生成一套：四个区域各吃自己的底色（编辑器 editor.background、
    // 侧栏 sideBar.background、底部面板 panel.background），页签条吃
    // editorGroupHeader.tabsBackground，选中页签回到编辑器底——与基准同构，
    // 四区不再都是同一个 dropdown.background（[W5]）。
    // 三条线各自对位基准语义位：组间分隔 editorGroup.border、页签分隔 tab.border、
    // 选中页签下划线 tab.selectedBorderTop。
    const QString qss =
        QStringLiteral(R"(
ads--CDockContainerWidget { background: %1; }
ads--CDockContainerWidget ads--CDockSplitter::handle { background: %5; }
ads--CDockAreaWidget { background: %1; }
ads--CDockAreaWidget[psArea="sidebar"] { background: %2; }
ads--CDockAreaWidget[psArea="auxiliaryBar"] { background: %2; }
ads--CDockAreaWidget[psArea="panel"] { background: %3; }
ads--CDockAreaTitleBar { background: %4; border-bottom: 1px solid %6; }
/* ADS 的 focus_highlighting 用 palette(highlight) 给聚焦态整条标题栏/活动页签上色，
   与 token 不同源。聚焦只该改边框与下划线，不该换底色。 */
ads--CDockAreaWidget[focused="true"] ads--CDockAreaTitleBar {
    background: %4;
    border-bottom: 1px solid %6;
}
ads--CDockWidget { background: transparent; }
/* 视图不做画布：树/表格/列表的底色跟所在 part 走（token 单一来源）。
   基准里 sideBar.background 与 panel.background 是两个 token，视图自己不许另带一档。 */
ads--CDockWidget[psRegion="sidebar"] QTreeView,
ads--CDockWidget[psRegion="sidebar"] QTreeWidget,
ads--CDockWidget[psRegion="sidebar"] QTableView,
ads--CDockWidget[psRegion="sidebar"] QListView,
ads--CDockWidget[psRegion="sidebar"] QStackedWidget,
ads--CDockWidget[psRegion="sidebar"] QTreeView > QWidget#qt_scrollarea_viewport,
ads--CDockWidget[psRegion="sidebar"] QScrollBar:vertical,
ads--CDockWidget[psRegion="sidebar"] QScrollBar:horizontal { background: %2; }
ads--CDockWidget[psRegion="panel"] QTreeView,
ads--CDockWidget[psRegion="panel"] QTreeWidget,
ads--CDockWidget[psRegion="panel"] QTableView,
ads--CDockWidget[psRegion="panel"] QListView,
ads--CDockWidget[psRegion="panel"] QStackedWidget,
ads--CDockWidget[psRegion="panel"] QTreeView > QWidget#qt_scrollarea_viewport,
ads--CDockWidget[psRegion="panel"] QScrollBar:vertical,
ads--CDockWidget[psRegion="panel"] QScrollBar:horizontal { background: %3; }
ads--CDockWidgetTab {
    background: transparent;
    border: none;
    border-right: 1px solid %6;
    padding: 0 6px;
    min-height: 28px;
}
ads--CDockWidgetTab[focused="true"] {
    background: transparent;
    border: none;
    border-right: 1px solid %6;
    padding: 0 6px;
    min-height: 28px;
}
ads--CDockWidgetTab[activeTab="true"] {
    background: %1;
    border-bottom: 2px solid %7;
}
ads--CDockWidgetTab[focused="true"][activeTab="true"] {
    background: %1;
    border-bottom: 2px solid %7;
}
ads--CDockWidgetTab QLabel { color: %8; background: transparent; }
ads--CDockWidgetTab[activeTab="true"] QLabel {
    color: %9;
    font-weight: 600;
    background: transparent;
}
)")
            .arg(panel, sideBarBg, panelBg, tabsBg, groupBorder, tabBorder, activeTabBorder, textMuted, text);
    // **必须缓存 dockQss**：主题信号早在 CDockManager 建好前就发出，未缓存时
    // 样式被静默跳过，页签继续走 ADS 的 palette 渐变（每组选中页签一块深灰）。
    m_dockQss = qss;
    if (m_dock && !qss.isEmpty())
        m_dock->setStyleSheet(m_adsBaseQss + qss);
}

QByteArray Layout::saveState() const { return m_dock ? m_dock->saveState() : QByteArray(); }

bool Layout::restoreState(const QByteArray &state) { return m_dock ? m_dock->restoreState(state) : false; }

bool Layout::isDockLayoutHealthy() const
{
    if (!m_dock)
        return false;

    // 中央编辑器页签 objectName：`ps.dock.editor`（真实编辑器）与
    // `ps.dock.central.tab.<n>`（后续页签）、`ps.dock.editor.watermark[.<n>]`（空组水印页签）。
    // 区域面板 dock 是 `ps.dock.<sidebar|panel|auxiliaryBar>.<n>`。健康布局里二者各占自己的
    // dock area；一旦某个区域面板与中央页签落在同一个 area，就是错乱快照
    // （编辑器被塞进底部面板组），不能落盘固化。
    auto isCentralTab = [](const QString &name) {
        return name == QLatin1String("ps.dock.editor") || name.startsWith(QLatin1String("ps.dock.editor.watermark")) ||
               name.startsWith(QLatin1String("ps.dock.central.tab."));
    };
    auto regionOf = [](const QString &name) -> QString {
        for (const char *prefix : {"ps.dock.sidebar.", "ps.dock.panel.", "ps.dock.auxiliaryBar."})
        {
            if (name.startsWith(QLatin1String(prefix)))
                return QLatin1String(prefix);
        }
        return QString();
    };

    const QMap<QString, ads::CDockWidget *> docks = m_dock->dockWidgetsMap();
    // area -> 是否见过中央页签 / 是否见过区域面板。
    // 键用非 const 指针：后面要量 area 的几何，持有 const 键还得 const_cast 回来，
    // 那是纯粹为了满足容器类型的假转换（tidy 也会拦）。
    QHash<ads::CDockAreaWidget *, bool> areaHasCentral;
    QHash<ads::CDockAreaWidget *, QString> areaRegion;
    for (ads::CDockWidget *dock : docks)
    {
        if (!dock)
            continue;
        ads::CDockAreaWidget *area = dock->dockAreaWidget();
        if (!area)
            continue;
        const QString name = dock->objectName();
        if (isCentralTab(name))
            areaHasCentral.insert(area, true);
        else
        {
            const QString region = regionOf(name);
            if (!region.isEmpty())
                areaRegion.insert(area, region);
        }
    }
    // 一个中央页签都没有 = 中央编辑器区已经丢了（整区关闭或关掉最后一个页签后，
    // ADS 会把空 area 从容器摘走）。这种快照同样不能落盘，否则每次启动中央都是空的。
    if (areaHasCentral.isEmpty())
        return false;
    for (auto it = areaHasCentral.constBegin(); it != areaHasCentral.constEnd(); ++it)
        if (areaRegion.contains(it.key()))
            return false;

    // 方位校验：区域页签必须落在编辑器区的对应侧（左栏贴左、底部贴下、辅助栏贴右）。
    // 历史坏快照里有"中央区被关掉、区域页签被 ADS 撑满整个容器"的形态，restoreState
    // 会把它如实还原成"区域页签占着中央列、编辑器挤成一条缝"，只能靠方位拦住。
    // 几何尚未成型（窗口没显示、面积为 0）时跳过：那时候所有 area 都是大零矩形，
    // 判了只会误伤正常快照；结构判定不受影响，仍然生效。
    ads::CDockWidget *editorDock = m_editor ? m_editor->editorDock() : nullptr;
    ads::CDockAreaWidget *editorArea = editorDock ? editorDock->dockAreaWidget() : nullptr;
    if (!editorArea || !editorArea->isVisible())
        return true;
    const QRect editorRect(editorArea->mapToGlobal(QPoint(0, 0)), editorArea->size());
    if (editorRect.isEmpty())
        return true;
    const QPoint editorCenter = editorRect.center();
    for (auto it = areaRegion.constBegin(); it != areaRegion.constEnd(); ++it)
    {
        ads::CDockAreaWidget *area = it.key();
        if (!area)
            continue;
        const QRect rect(area->mapToGlobal(QPoint(0, 0)), area->size());
        // 收窄到 0 的隐藏区不算错位：它只是被用户收起了（显隐由命令承载）。
        if (rect.isEmpty())
            continue;
        const QPoint center = rect.center();
        if (it.value() == QLatin1String("ps.dock.sidebar.") && center.x() >= editorCenter.x())
            return false;
        if (it.value() == QLatin1String("ps.dock.auxiliaryBar.") && center.x() <= editorCenter.x())
            return false;
        if (it.value() == QLatin1String("ps.dock.panel.") && center.y() <= editorCenter.y())
            return false;
    }
    return true;
}

bool Layout::rehomeRegionDocks()
{
    using nextpilot::plotscope::workbench::ViewContainerLocation;
    if (!m_dock || !m_editor)
        return false;
    ads::CDockWidget *editorDock = m_editor->editorDock();
    ads::CDockAreaWidget *editorArea = editorDock ? editorDock->dockAreaWidget() : nullptr;
    if (!editorArea)
        return false;

    // 区域页签的身份只看 objectName 前缀，不看缓存的 area：坏快照恢复时整棵 area
    // 树已被 ADS 重建，m_lastArea 里的 QPointer 会悬空/改指向别的区。
    const auto regionKeyOf = [](ads::CDockWidget *dock) -> QString {
        const QString name = dock ? dock->objectName() : QString();
        for (const char *prefix : {"ps.dock.sidebar.", "ps.dock.panel.", "ps.dock.auxiliaryBar."})
            if (name.startsWith(QLatin1String(prefix)))
                return QString::fromLatin1(prefix);
        return QString();
    };

    bool moved = false;
    for (const ViewContainerLocation location :
         {ViewContainerLocation::Sidebar, ViewContainerLocation::Panel, ViewContainerLocation::AuxiliaryBar})
    {
        QList<ads::CDockWidget *> docks = m_docksByArea.value(location);
        docks.erase(std::remove(docks.begin(), docks.end(), nullptr), docks.end());
        if (docks.isEmpty())
            continue;
        const QString regionKey = regionKeyOf(docks.first());
        // 该区当前那条 area 是否"干净"（只装本区页签）：干净就原地不动，只把它需要
        // 的参照区换掉；脏（与中央页签或别的区混在一起）则整条重建。
        ads::CDockAreaWidget *area = nullptr;
        if (ads::CDockAreaWidget *current = docks.first()->dockAreaWidget())
        {
            bool clean = true;
            for (ads::CDockWidget *member : current->dockWidgets())
                if (!member || regionKeyOf(member) != regionKey)
                {
                    clean = false;
                    break;
                }
            if (clean)
                area = current;
        }
        for (ads::CDockWidget *dock : docks)
        {
            if (!dock)
                continue;
            ads::CDockAreaWidget *current = dock->dockAreaWidget();
            if (area && current == area)
                continue;
            // 首个页签按方位新建一条 area（参照编辑器区，才有"贴边"语义）；
            // 其余页签并进这条 area 成页签。
            ads::CDockAreaWidget *target = area ? m_dock->addDockWidgetTabToArea(dock, area)
                                                : m_dock->addDockWidget(adsAreaFor(location), dock, editorArea);
            if (!target)
                continue;
            area = target;
            moved = true;
        }
        if (!area)
            continue;
        m_lastArea.insert(location, area);
        tagDockAreaRegion(area, location);
        if (!m_panels.contains(location))
            m_panels.insert(location, docks.first());
        area->setDockAreaFlag(ads::CDockAreaWidget::HideSingleWidgetTitleBar, false);
        area->setAllowedAreas(ads::LeftDockWidgetArea | ads::RightDockWidgetArea | ads::BottomDockWidgetArea);
        tagDockAreaRegion(area, location);
        if (location == ViewContainerLocation::Sidebar)
        {
            area->setMinimumWidth(170);
            area->setMaximumWidth(360);
        }
    }
    if (moved)
    {
        // 归位后比例要重算：坏快照留下的分割器尺寸会让编辑器还是被挤成一条。
        applyProportions(m_editor);
        if (ads::CDockWidget *central = m_editor->editorDock())
            activateDock(central);
    }
    return moved;
}

void Layout::tagDockAreaRegion(ads::CDockAreaWidget *area,
                               nextpilot::plotscope::workbench::ViewContainerLocation location)
{
    if (!area)
        return;
    // Qt 侧没有 VSCode 的 partId，用动态属性把"这条 area 属于哪个区域"交给 QSS：
    // 侧栏吃 sideBar.background、底部面板吃 panel.background、编辑器区吃
    // editor.background，四区不再共用同一个 dropdown.background（[W5]）。
    //
    // 用属性而不是 objectName：#id 选择器的结果会被 Qt 样式引擎缓存，事后改
    // objectName 不 repolish 就不生效；动态属性变更会自动 repolish。
    using nextpilot::plotscope::workbench::ViewContainerLocation;
    QString name;
    switch (location)
    {
        case ViewContainerLocation::Sidebar: name = QStringLiteral("sidebar"); break;
        case ViewContainerLocation::AuxiliaryBar: name = QStringLiteral("auxiliaryBar"); break;
        case ViewContainerLocation::Panel: name = QStringLiteral("panel"); break;
        default: return;
    }
    // area 会被 ADS 在 restoreState / 布局重建时整棵换成新对象，调用方每次拿到新
    // area 都要重新打标；同值重复设置无副作用。
    if (area->property("psArea").toString() != name)
        area->setProperty("psArea", name);
}

void Layout::tagDockRegion(ads::CDockWidget *dock, nextpilot::plotscope::workbench::ViewContainerLocation location)
{
    if (!dock)
        return;
    // 区域底色的落点。ADS 的 CDockAreaWidget 没有 paintEvent，QSS 的 background 对它
    // 不生效（实测把整条 area 改洋红，屏幕纹丝不动）；真正画得出来的是视图本体
    // （树/表/列表的空白与行底色）。所以把"这条页签属于哪个区域"打在 dock 上，
    // QSS 用属性选择器把该区域的底色发给它里面的视图——颜色只有一个来源
    // （所在 part 的 token），视图不另带画布底色。
    using nextpilot::plotscope::workbench::ViewContainerLocation;
    QString name;
    switch (location)
    {
        case ViewContainerLocation::Sidebar: name = QStringLiteral("sidebar"); break;
        case ViewContainerLocation::AuxiliaryBar: name = QStringLiteral("auxiliaryBar"); break;
        case ViewContainerLocation::Panel: name = QStringLiteral("panel"); break;
        default: return;
    }
    if (dock->property("psRegion").toString() != name)
        dock->setProperty("psRegion", name);
}

void Layout::activateDock(ads::CDockWidget *dock)
{
    // 为什么要绕开 ADS：CDockAreaWidget::setCurrentIndex() 开头有一条早退
    //   if (cw == nw && !nw->isHidden()) return;
    // index 与内容栈可能已错位（index 指向目标、栈里还是别人），早退就吞掉切换，
    // currentChanged 也不发——任何"在 signal 上兜底"的做法都救不回来（实测点页签不换内容）。
    // 这里直接按 content 的祖先链找它所在的 QStackedWidget 再切，
    // 不用 area->findChild（会命中别的嵌套栈，Qt 报 "not contained in stack"）。
    if (!dock)
        return;
    if (auto *area = dock->dockAreaWidget())
        area->setCurrentDockWidget(dock);
    QWidget *content = dock->widget();
    if (!content)
        return;
    for (QWidget *parent = content->parentWidget(); parent; parent = parent->parentWidget())
    {
        if (auto *stack = qobject_cast<QStackedWidget *>(parent))
        {
            if (stack->indexOf(content) >= 0)
            {
                stack->setCurrentWidget(content);
                break;
            }
        }
    }
    content->show();
    content->update();
}

void Layout::setCentralContent(QWidget *content, const QString &title, const QString &icon, int groupIndex,
                               const nextpilot::plotscope::workbench::EditorInputPtr &input)
{
    if (!content)
        return;
    if (!m_dock)
        ensureDock(m_window, m_editor);
    if (!m_editor)
        return;
    // 首个内容替换占位，之后的内容并成页签——画家/脚本编辑器同一套逻辑，
    // 由 EditorPart 持有中央区状态（含页签 seq 与 feature 口径）。
    // 不进 m_dockByWidget：中央页签关掉即销毁，按内容记住 dock 会在销毁后
    // 留下悬空指针。中央区的内容→页签由 EditorPart::dockForContent 现查。
    m_editor->setContent(content, title, icon.isEmpty() ? QIcon() : iconFor(icon, m_languages, m_datatypes), groupIndex,
                         input);
}

ads::CDockWidget *Layout::pageDock(const QString &pageKey) const { return m_dockByKey.value(pageKey, nullptr); }

bool Layout::removeDock(const QString &pageKey)
{
    auto it = m_dockByKey.find(pageKey);
    if (it == m_dockByKey.end())
        return false;
    ads::CDockWidget *dock = it.value();
    m_dockByKey.erase(it);
    if (!dock)
        return false;

    if (QWidget *content = dock->widget())
        m_dockByWidget.remove(content);

    ads::CDockAreaWidget *area = dock->dockAreaWidget();
    for (auto areaIt = m_docksByArea.begin(); areaIt != m_docksByArea.end(); ++areaIt)
    {
        areaIt.value().removeAll(dock);
        if (m_panels.value(areaIt.key()) == dock)
            m_panels[areaIt.key()] = areaIt.value().isEmpty() ? nullptr : areaIt.value().first();
    }
    // 最后一个页签被移除时，ADS 会把 DockArea 一起销毁；别留指向已销毁 area 的缓存。
    for (auto lastIt = m_lastArea.begin(); lastIt != m_lastArea.end();)
    {
        if (lastIt.value() == area)
            lastIt = m_lastArea.erase(lastIt);
        else
            ++lastIt;
    }

    dock->deleteDockWidget();
    return true;
}

ads::CDockSplitter *Layout::rootHorizontalSplitter() const
{
    for (const auto location : {nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar,
                                nextpilot::plotscope::workbench::ViewContainerLocation::AuxiliaryBar})
    {
        if (ads::CDockWidget *dock = m_panels.value(location))
            if (ads::CDockAreaWidget *area = dock->dockAreaWidget())
                if (ads::CDockSplitter *splitter = area->parentSplitter())
                    return splitter;
    }
    return nullptr;
}

bool Layout::setPageVisible(const QString &pageKey, bool visible)
{
    ads::CDockWidget *dock = pageDock(pageKey);
    if (!dock)
        return false;
    ads::CDockSplitter *rootHSplit = rootHorizontalSplitter();
    const QList<int> rootHSizes = rootHSplit ? rootHSplit->sizes() : QList<int>();
    // 旧布局可能把面板留成浮动窗口；打开时先收回所属停靠区，再切显隐。
    // 页签被关掉（toggleView(false) 后所在停靠区随之销毁）的 dock 已经没有 area，
    // 直接 toggleView(true) 会让 ADS 新建一个浮动窗口（[W14] 活动栏切回视图看不见）。
    // 先按 m_docksByArea 记录的归属重新挂回停靠区。
    if (visible && !dock->dockAreaWidget())
    {
        for (auto it = m_docksByArea.constBegin(); it != m_docksByArea.constEnd(); ++it)
        {
            if (it.value().contains(dock))
            {
                m_dock->addDockWidget(static_cast<ads::DockWidgetArea>(areaFor(it.key())), dock);
                break;
            }
        }
    }
    else if (visible && dock->isFloating())
    {
        for (auto it = m_docksByArea.constBegin(); it != m_docksByArea.constEnd(); ++it)
        {
            if (it.value().contains(dock))
            {
                m_dock->addDockWidget(static_cast<ads::DockWidgetArea>(areaFor(it.key())), dock);
                break;
            }
        }
    }
    dock->toggleView(visible);
    // 开关底部面板不允许带动根横向分割器重排：左右栏宽度按操作前复位。
    if (rootHSplit && rootHSplit->count() == rootHSizes.size())
        rootHSplit->setSizes(rootHSizes);
    if (visible)
        activateDock(dock);
    return true;
}

bool Layout::isPageVisible(const QString &pageKey) const
{
    ads::CDockWidget *dock = pageDock(pageKey);
    return dock && !dock->isClosed();
}

QString Layout::pageTitle(const QString &pageKey) const
{
    ads::CDockWidget *dock = pageDock(pageKey);
    return dock ? dock->windowTitle() : QString();
}

bool Layout::focusPanel(QWidget *panel)
{
    if (!panel || !m_dock)
        return false;
    // 直查内容 widget -> dock 页签映射（ADS 自带 map 按 objectName 索引不可靠）。
    // 不走 CDockWidget::raise()：它先判 isClosed()，面板曾关过页签（closed 但未销毁）时
    // raise 会被静默跳过——表现就是"点页签/请求聚焦，内容不跟着切"。
    auto activate = [](ads::CDockWidget *dw) {
        if (!dw || !dw->dockAreaWidget())
            return false;
        activateDock(dw); // 与页签点击同一口径：高亮与内容栈一起换
        return true;
    };
    if (activate(m_dockByWidget.value(panel, nullptr)))
        return true;
    // 中央区页签不在上面那张表里，按内容向 EditorPart 现查（跨组也能命中）。
    if (m_editor && activate(m_editor->dockForContent(panel)))
        return true;
    // 兜底：映射表没命中（面板被重建/换过实例）时按 content 指针逐个扫。
    for (auto it = m_docksByArea.constBegin(); it != m_docksByArea.constEnd(); ++it)
        for (ads::CDockWidget *dw : it.value())
            if (dw && dw->widget() == panel && activate(dw))
                return true;
    return false;
}

bool Layout::focusByViewId(const QString &viewId)
{
    if (viewId.isEmpty())
        return false;
    ads::CDockWidget *dock = pageDock(viewId);
    if (!dock)
        return false;
    activateDock(dock);
    return true;
}

bool Layout::focusByTitle(nextpilot::plotscope::workbench::ViewContainerLocation location, const QString &title)
{
    for (ads::CDockWidget *dw : m_docksByArea.value(location))
    {
        if (dw && dw->windowTitle() == title)
        {
            activateDock(dw);
            return true;
        }
    }
    return false;
}

bool Layout::moveSidebar(bool toLeft)
{
    // 对位基准 MoveSidebar{Left,Right}Action（layoutActions.ts:123/131）：主侧栏整体在
    // 左/右 dock 区之间搬移。基准 run 先查 getSideBarPosition()，已在目标侧直接返回——
    // 幂等空操作；本仓位置真源是 m_sidebarRight。
    using nextpilot::plotscope::workbench::ViewContainerLocation;
    if (m_sidebarRight == !toLeft)
        return true;
    QList<ads::CDockWidget *> docks = m_docksByArea.value(ViewContainerLocation::Sidebar);
    docks.removeAll(nullptr);
    if (docks.isEmpty() || !m_dock)
        return false;

    // 记录根分割器尺寸与侧栏宽度：搬移后原样复位，不允许 ADS 重排把比例拉乱。
    ads::CDockSplitter *rootHSplit = rootHorizontalSplitter();
    const QList<int> rootHSizes = rootHSplit ? rootHSplit->sizes() : QList<int>();
    const int sidebarWidth = docks.first()->dockAreaWidget() ? docks.first()->dockAreaWidget()->width() : 0;

    // removeDockWidget 只把 dock 移出停靠系统、不销毁 widget（DockManager.h:899 注释），
    // 随后 addDockWidget 重挂到目标侧即可。先全部摘下再统一挂，避免半搬状态。
    for (ads::CDockWidget *dock : docks)
        m_dock->removeDockWidget(dock);
    ads::CDockAreaWidget *newArea = nullptr;
    for (ads::CDockWidget *dock : docks)
    {
        ads::CDockAreaWidget *area = newArea;
        if (area)
            newArea = m_dock->addDockWidgetTabToArea(dock, area);
        else
            newArea = m_dock->addDockWidget(toLeft ? ads::LeftDockWidgetArea : ads::RightDockWidgetArea, dock);
        if (!newArea)
            return false;
    }
    m_lastArea.insert(ViewContainerLocation::Sidebar, newArea);
    m_sidebarRight = !toLeft;
    if (rootHSplit && !rootHSizes.isEmpty())
        rootHSplit->setSizes(rootHSizes);
    // 侧栏宽度是视觉锚点：换侧后保持同一列宽（对位基准拖栏换侧宽度跟随的观感）。
    if (newArea && sidebarWidth > 0)
        newArea->setFixedWidth(sidebarWidth);
    return true;
}

void Layout::addDock(nextpilot::plotscope::workbench::ViewContainerLocation location, const QString &title,
                     QWidget *content, const QString &icon, const QString &pageKey)
{
    using nextpilot::plotscope::workbench::ViewContainerLocation;
    if (!content || !m_dock || !m_editor)
        return;

    // **中央区必须先于侧边区注册**——这是 ADS 的硬性布局约束。
    //
    // 原因在 ADS 的 addDockArea()：它只在"区域内 dock 数量 <= 1"时才按
    // 插入参数重设根分割器方向。所以谁先注册谁决定最终方向：
    //   先侧边区(Horizontal) → 再中央区(Vertical) → 根分割器被翻成垂直，
    //                          于是数据集树在上、画布在下；
    //   先中央区(Vertical)   → 再侧边区(Horizontal) → 根分割器保持水平，
    //                          得到「左侧树 | 中央画布」。
    //
    // Editor 区在 ensureDockManager() 之后立刻装：中央区内容先到就先装中央区，
    // 侧边区永远后装（顺序约束见 EditorPart::install 注释）。
    if (!m_editor->installed())
        m_editor->install();

    // 诊断并入底部面板组（ViewContainerLocation::Panel）：归一化在边界完成，进程内只传枚举。

    // 新增底部/辅助区 dock 时先记住根横向分割器尺寸，挂完原样复位；
    // 不允许 ADS 因新增面板把左栏 240 拉宽。
    ads::CDockSplitter *rootHSplit = location == nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar
                                         ? nullptr
                                         : rootHorizontalSplitter();
    const QList<int> rootHSizes = rootHSplit ? rootHSplit->sizes() : QList<int>();

    // 左栏不再是一个承载 section 栈的 dock：数据源、脚本文件等各自是独立
    // CDockWidget，才能像 VS Code 一样跨左/右/底拖动。
    auto *dock = new ads::CDockWidget(m_dock, title);
    // objectName 必须唯一：dockWidgetsMap/findDockWidget 按名索引，同区多面板
    // 撞名会让后面的覆盖前面的（"脚本调试"曾被"属性"顶掉）。加序号消歧。
    dock->setObjectName(QStringLiteral("ps.dock.%1.%2").arg(viewContainerLocationName(location)).arg(m_dockSeq++));
    // 视图标题栏动作（VS Code 的 view/title）：只认面板类型 id，不看区域名——
    // 模块在哪个区开面板不改变"这是哪个视图"的语义。
    if (!pageKey.isEmpty())
    {
        const QList<QAction *> actions = m_titleActions ? m_titleActions(dock, pageKey) : QList<QAction *>{};
        if (!actions.isEmpty())
            dock->setTitleBarActions(actions);
    }
    m_dockByWidget.insert(content, dock);
    m_docksByArea[location].append(dock); // 该区页签序列（panelTitles 断言/诊断用）
    if (!pageKey.isEmpty())
        m_dockByKey.insert(pageKey, dock); // 视图页逐页开关按钮的定位表
    // 标题栏图标：先认面板自己声明的图标（同一侧栏并列多个面板时才分得开），
    // 没有声明才退回该区域的默认图标。
    static const QHash<ViewContainerLocation, const char *> kDockIcons = {
        {ViewContainerLocation::Sidebar, "data_table"},
        {ViewContainerLocation::AuxiliaryBar, "panel"},
        {ViewContainerLocation::Panel, "history"}};
    QString iconName = icon;
    if (iconName.isEmpty())
    {
        const auto it = kDockIcons.constFind(location);
        if (it != kDockIcons.constEnd())
            iconName = QString::fromLatin1(it.value());
    }
    dock->setIcon(iconFor(iconName, m_languages, m_datatypes));
    // 标题文字不再带一块异色底——但**不写内联样式**：页签外观统一交给
    // 本部件 applyDockTheme() 生成的 dock QSS（token 化、四组一致）。内联样式优先级
    // 高于 ADS 的 activeTab 选择器，写一条 `background: transparent` 就会把
    // 选中底色与渐变一起抹平，四组页签从此看不出当前是哪一个（历史缺陷）。
    if (auto *tab = dock->tabWidget())
    {
        // 页签点击**在 clicked 上强制同步**，不依赖 ADS 的 setCurrentIndex 早退路径：
        // 该函数开头 `if (cw == nw && !nw->isHidden()) return;` 时 index 与内容栈的
        // currentWidget 可能已经错位（index=目标、栈里仍是别人），早退就吞掉切换，
        // currentChanged 也不发——在 signal 上兜底救不回来。这里直接改内容栈。
        for (auto *tabWidget : tab->findChildren<ads::CDockWidgetTab *>())
        {
            QObject::connect(
                tabWidget, &ads::CDockWidgetTab::clicked, tabWidget,
                [tabWidget]() { activateDock(tabWidget->dockWidget()); }, Qt::UniqueConnection);
        }
    }
    dock->setWidget(content);
    // 先给页签打归属标记，QSS 才能按区域把底色发给它里面的视图。
    tagDockRegion(dock, location);
    ActivitybarPart::applyDockFeatures(dock);

    // 底部面板不参与横向缩放：它只挂在编辑器区下方，宽度跟着中央区走，只约束高度。
    if (location == nextpilot::plotscope::workbench::ViewContainerLocation::Panel)
    {
        content->setMinimumHeight(120);
    }
    else
    {
        content->setMinimumWidth(170);
    }

    // 同侧第二个及以后的面板并成标签页，不向下堆叠。
    // firstOfArea = 该侧第一个面板：只有它负责"抢占初始焦点"。
    // 后续面板只加进 tab，不抢当前显示——否则启动后显示哪个面板取决于装配顺序
    // （谁最后装配谁露脸），注册顺序一变（例如新增扩展包改了链接顺序）默认面板就跟着变。
    // ADS 在 restoreState()/布局重建时会 deleteLater() 整棵 area 树，缓存的 QPointer
    // 随之置 null。此时必须当"该区域尚无 area"处理并重新创建，否则把已销毁的
    // area 传给 addDockWidgetTabToArea 会在 qobject_cast 时崩溃。
    ads::CDockAreaWidget *cachedArea = m_lastArea.value(location).data();
    const bool firstOfArea = !cachedArea;
    ads::CDockAreaWidget *dockArea = nullptr;
    if (cachedArea)
    {
        dockArea = m_dock->addDockWidgetTabToArea(dock, cachedArea);
    }
    else
    {
        // 底部面板挂在**编辑器区下方**（VS Code 式）：带参照 area 分割，底部宽度
        // 天然等于中央区宽度，左右侧栏保持通栏全高。参照区为空（中央尚未装）时
        // 退回 root 分割器，行为与旧版一致。
        ads::CDockAreaWidget *refArea = nullptr;
        if (location == nextpilot::plotscope::workbench::ViewContainerLocation::Panel)
            if (ads::CDockWidget *editorDock = m_editor->editorDock())
                refArea = editorDock->dockAreaWidget();
        dockArea = m_dock->addDockWidget(adsAreaFor(location), dock, refArea);
        m_lastArea.insert(location, dockArea);
        if (!m_panels.contains(location))
            m_panels.insert(location, dock);
    }
    // 新面板一律前置，并且**显式同步 tab 与内容**：
    // ADS 的 addDockWidgetTabToArea 只保证"加进去了"，不保证 tab 高亮跟着走；
    // 实测出现过"tab 高亮在『脚本文件』、内容区却是『数据源』"的错位
    // （点一下 tab 才对齐），这里由绑定器统一收口，不依赖 ADS 默认行为。
    if (dockArea)
    {
        tagDockAreaRegion(dockArea, location);
        if (location == nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar)
        {
            // 宽度上限挂在 dock area 上，内容才能填满 dock；不能靠内容 maxWidth 留边。
            dockArea->setMinimumWidth(170);
            dockArea->setMaximumWidth(360);
        }
        // 视图只允许在左/右/底三槽之间移动，不能停进 Editor 区或顶部。
        dockArea->setAllowedAreas(ads::LeftDockWidgetArea | ads::RightDockWidgetArea | ads::BottomDockWidgetArea);
        // 页签切换后**强制 show 目标内容**：
        // ADS 的 setCurrentIndex() 里有 `if (cw == nw && !nw->isHidden()) return;`
        // 早退——当内容栈的 currentWidget 已经是目标、而该 widget 处于 hidden 时，
        // 点页签只会移动高亮，内容不重画（实测"点『数据源』页签，左栏仍是脚本库"）。
        // 这里在 currentChanged 上兜底 show，切页签一律以内容为准。
        QObject::connect(dockArea, &ads::CDockAreaWidget::currentChanged, dockArea, [dockArea](int index) {
            ads::CDockWidget *target = dockArea->dockWidget(index);
            if (!target)
                return;
            if (QWidget *content = target->widget())
            {
                content->show();
                content->update();
            }
        });
        // 延迟一拍再置前：布局恢复（restoreState）期间 ADS 会**静默忽略**
        // setCurrentDockWidget（isRestoringState() 直接 return），于是"加进去的是 A、
        // 高亮留在 B"就固定下来了——启动后点页签才对齐。放到事件循环下一拍，
        // 恢复已结束，置前真正生效；QPointer 防 dock 在期间被销毁。
        if (firstOfArea)
        {
            // 首帧事件循环里 ADS 还在收尾（tab 插入会把新页签排到前面），0ms 置前会被
            // 后续装配覆盖；给一拍余量再置前，保证"第一个装配的面板"就是初始显示面板。
            QTimer::singleShot(200, dock, [dock]() {
                if (!dock)
                    return;
                activateDock(dock);
            });
        }
    }

    // 侧边停靠区**不隐藏标题栏**：ADS 的拖动抓手就是标题栏（单面板时没有 tab 行可拖），
    // 一旦 HideSingleWidgetTitleBar=true，面板就只剩内容区，用户既拖不动也浮不起来——
    // 那样 ADS 的停靠/浮动能力就失效了。只对中央区设这个 flag，侧边区一律保留标题栏。
    // 多面板合并成 tab 时标题栏自然出现，无需在此另设。
    if (rootHSplit && rootHSplit->count() == rootHSizes.size())
        rootHSplit->setSizes(rootHSizes);
}

void Layout::applyProportions(EditorPart *editor)
{
    if (!m_dock || !editor)
        return;
    ads::CDockWidget *centralDock = editor->editorDock();
    if (!centralDock)
        return;
    ads::CDockAreaWidget *centralArea = centralDock->dockAreaWidget();
    if (!centralArea)
        return;

    // ---- 1) 纵向：编辑器 | 底部面板 ----
    // 底部面板挂在中央区下方后，中央 area 的 parentSplitter 就是这条纵向分割器。
    // 左右侧栏不在这条链上，所以它们天然通栏全高。
    if (ads::CDockSplitter *vsp = centralArea->parentSplitter())
    {
        if (vsp->count() == 2)
        {
            const QList<int> vs = vsp->sizes();
            int totalH = 0;
            for (int v : vs)
                totalH += v;
            if (totalH >= 400) // 窗口还没真正布局出来时别硬塞
            {
                QWidget *centerChild = childOfSplitter(centralArea, vsp);
                QWidget *bottomChild = nullptr;
                if (ads::CDockWidget *bd =
                        m_panels.value(nextpilot::plotscope::workbench::ViewContainerLocation::Panel))
                    if (ads::CDockAreaWidget *ba = bd->dockAreaWidget())
                        bottomChild = childOfSplitter(ba, vsp);
                const int ci = centerChild ? vsp->indexOf(centerChild) : -1;
                const int bi = bottomChild ? vsp->indexOf(bottomChild) : -1;
                if (ci >= 0 && bi >= 0 && ci != bi)
                {
                    const int bottomPx = qBound(120, int(totalH * 0.28), qMax(120, totalH - 300));
                    QList<int> want = vs;
                    want[bi] = bottomPx;
                    want[ci] = qMax(300, totalH - bottomPx);
                    vsp->setSizes(want);
                }
            }
        }
    }

    // ---- 2) 横向：左侧 240–360 | 编辑器 | 右侧 300 ----
    // 从侧栏 area 取 root 水平分割器：中央 area 的 parentSplitter 此时已是纵向，
    // 不能再用它算左右宽度（旧实现就是这么错的）。
    ads::CDockWidget *sideDock = m_panels.value(nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar);
    if (!sideDock)
        sideDock = m_panels.value(nextpilot::plotscope::workbench::ViewContainerLocation::AuxiliaryBar);
    ads::CDockAreaWidget *sideArea = sideDock ? sideDock->dockAreaWidget() : nullptr;
    ads::CDockSplitter *hsp = sideArea ? sideArea->parentSplitter() : nullptr;
    if (!hsp)
        return;
    const QList<int> sizes = hsp->sizes();
    if (sizes.size() < 2)
        return;
    int total = 0;
    for (int v : sizes)
        total += v;
    if (total < 800)
        return; // 窗口还没真正布局出来

    QWidget *centerChild = childOfSplitter(centralArea, hsp);
    if (!centerChild)
        return;
    const int ci = hsp->indexOf(centerChild);
    if (ci < 0)
        return;

    QWidget *sidebarChild = childOfSplitter(sideArea, hsp);
    const int si = sidebarChild ? hsp->indexOf(sidebarChild) : -1;

    // 首次运行（调用方已保证没有保存布局）：侧栏落在默认 240px，而不是 ADS 的
    // 初始 sizeHint；上限 360px。右侧 300px；余下全部归中央。
    QList<int> want = sizes;
    int sides = 0;
    const int sidebarDefault = defaultRegionSize(nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar).width;
    for (int i = 0; i < sizes.size(); ++i)
    {
        if (i == ci)
            continue;
        if (i < ci)
            want[i] = (i == si) ? qBound(170, sidebarDefault, 360) : qMin(sizes.at(i), 360);
        else
            want[i] = qMin(sizes.at(i), 300);
        sides += want[i];
    }
    want[ci] = qMax(480, total - sides);
    hsp->setSizes(want);
}

QJsonObject Layout::geometrySnapshot(QMainWindow *window, EditorPart *editor, StatusbarPart *statusbar) const
{
    QJsonObject out;
    if (!window)
        return out;

    // 中央区单独取：它是左右分栏与上下分栏的交点。
    if (editor)
        if (ads::CDockWidget *editorDock = editor->editorDock())
            if (auto *area = editorDock->dockAreaWidget())
                out.insert(QStringLiteral("editor"), rectInWindow(area, window));

    for (const nextpilot::plotscope::workbench::ViewContainerLocation location :
         {nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar,
          nextpilot::plotscope::workbench::ViewContainerLocation::AuxiliaryBar,
          nextpilot::plotscope::workbench::ViewContainerLocation::Panel})
    {
        ads::CDockWidget *dock = m_panels.value(location);
        if (!dock)
            continue;
        if (auto *dockArea = dock->dockAreaWidget())
            out.insert(nextpilot::plotscope::workbench::viewContainerLocationName(location),
                       rectInWindow(dockArea, window));
    }

    if (statusbar)
        if (QStatusBar *status = statusbar->bar())
            out.insert(QStringLiteral("statusBar"), rectInWindow(status, window));
    return out;
}

} // namespace nextpilot::plotscope::workbench
