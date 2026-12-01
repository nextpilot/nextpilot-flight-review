#include "Layout.h"

#include "Part.h"

#include "parts/activitybar/ActivitybarPart.h"
#include "parts/editor/EditorPart.h"
#include "parts/panel/PanelPart.h"
#include "parts/statusbar/StatusbarPart.h"

#include "workbench/common/views/ViewContainerLocation.h"
#include "workbench/common/include/IThemeService.h"

// ADS（vendored）：用相对路径引入，避开与本目录同名文件的歧义。
#include "../../../3rdparty/ads/src/DockAreaWidget.h"
#include "../../../3rdparty/ads/src/DockManager.h"
#include "../../../3rdparty/ads/src/DockSplitter.h"
#include "../../../3rdparty/ads/src/DockManager.h"
#include "../../../3rdparty/ads/src/DockWidget.h"
#include "../../../3rdparty/ads/src/DockWidgetTab.h"

#include <QMainWindow>
#include <QFile>
#include <QIcon>
#include <QJsonObject>
#include <QStatusBar>
#include <QSplitter>
#include <QTimer>
#include <QStackedWidget>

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
QIcon iconFor(const QString &name)
{
    if (name.isEmpty())
        return QIcon();
    const QString path = QStringLiteral(":/icons/%1.svg").arg(name);
    if (!QFile::exists(path))
        return QIcon();
    return QIcon(path);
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
Dimension defaultRegionSize(nextpilot::plotscope::workbench::ViewContainerLocation location)
{
    switch (location)
    {
        case nextpilot::plotscope::workbench::ViewContainerLocation::Sidebar: return Dimension{240, 0};
        default: return Dimension{0, 0};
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

Dimension Layout::regionSize(nextpilot::plotscope::workbench::ViewContainerLocation location) const
{
    return m_regionSizes.value(int(location), defaultRegionSize(location));
}

void Layout::setRegionSize(nextpilot::plotscope::workbench::ViewContainerLocation location, const Dimension &size)
{
    m_regionSizes.insert(int(location), size);
}

void Layout::layout(const Dimension &dimension)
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
    ads::CDockManager::setConfigFlag(ads::CDockManager::ActiveTabHasCloseButton, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::AllTabsHaveCloseButton, false);
    ads::CDockManager::setConfigFlag(ads::CDockManager::DockAreaDynamicTabsMenuButtonVisibility);
    ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize);
    ads::CDockManager::setAutoHideConfigFlags(ads::CDockManager::DefaultAutoHideConfig);
    m_window = window;
    m_editor = editor;
    setDock(new ads::CDockManager(window));
    if (editor)
        editor->attach(m_dock);
    // 保留 ADS 构造时装上的内建样式表：换肤时以它为底再叠停靠区样式。
    // （内建表里有 ADS 必需的图标 url 规则，整体替换会把关闭/浮动按钮图标弄丢。）
    m_adsBaseQss = m_dock->styleSheet();
    // 换肤信号早于本函数时（m_dock 还不存在），applyDockTheme 只把样式缓存下来；
    // 这里建完立刻补应用，保证第一帧就是统一外观。
    if (!m_dockQss.isEmpty())
        m_dock->setStyleSheet(m_adsBaseQss + m_dockQss);
    // 停靠容器刚建好：交给 Workbench 拼装（ActivityBar | dock 通栏）。
    if (m_dockCreated)
        m_dockCreated();
}

QWidget *Layout::dockHost(QMainWindow *window, EditorPart *editor)
{
    ensureDock(window, editor);
    return m_dock;
}

void Layout::applyDockTheme(const nextpilot::plotscope::workbench::IThemeService &theme)
{
    const QString panel = theme.color(QStringLiteral("panel")).name();
    const QString border = theme.color(QStringLiteral("border")).name();
    const QString window = theme.color(QStringLiteral("window")).name();
    const QString accent = theme.color(QStringLiteral("accent")).name();
    const QString textMuted = theme.color(QStringLiteral("textMuted")).name();
    const QString text = theme.color(QStringLiteral("text")).name();
    // ADS 自带 default_linux.css 用 palette 画容器与页签，与 token 面板底色不同源。
    // 这里按 token 生成一套，四个停靠组统一为「未选中灰底、选中面板底 + 主色下划线」。
    const QString qss = QStringLiteral(R"(
ads--CDockContainerWidget { background: %1; }
ads--CDockContainerWidget ads--CDockSplitter::handle { background: %2; }
ads--CDockAreaWidget { background: %1; }
ads--CDockAreaTitleBar { background: %1; border-bottom: 1px solid %2; }
ads--CDockWidget { background: %1; border: none; }
ads--CDockWidgetTab {
    background: %3;
    border: none;
    border-right: 1px solid %2;
    padding: 0 6px;
    min-height: 28px;
}
ads--CDockWidgetTab[activeTab="true"] {
    background: %1;
    border-bottom: 2px solid %4;
}
ads--CDockWidgetTab QLabel { color: %5; background: transparent; }
ads--CDockWidgetTab[activeTab="true"] QLabel {
    color: %6;
    font-weight: 600;
    background: transparent;
}
)")
                            .arg(panel, border, window, accent, textMuted, text);
    // **必须缓存 dockQss**：主题信号早在 CDockManager 建好前就发出，未缓存时
    // 样式被静默跳过，页签继续走 ADS 的 palette 渐变（每组选中页签一块深灰）。
    m_dockQss = qss;
    if (m_dock && !qss.isEmpty())
        m_dock->setStyleSheet(m_adsBaseQss + qss);
}

QByteArray Layout::saveState() const { return m_dock ? m_dock->saveState() : QByteArray(); }

bool Layout::restoreState(const QByteArray &state) { return m_dock ? m_dock->restoreState(state) : false; }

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

void Layout::setCentralContent(QWidget *content, const QString &title, const QString &icon, int groupIndex)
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
    m_editor->setContent(content, title, icon.isEmpty() ? QIcon() : iconFor(icon), groupIndex);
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
    if (visible && dock->isFloating())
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
    dock->setIcon(iconFor(iconName));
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
    const bool firstOfArea = !m_lastArea.contains(location);
    ads::CDockAreaWidget *dockArea = nullptr;
    if (m_lastArea.contains(location))
    {
        dockArea = m_dock->addDockWidgetTabToArea(dock, m_lastArea.value(location));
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
