#include "parts/activitybar/activitybarPart.h"

#include "workbench/services/views/common/viewsService.h"
#include "workbench/browser/layout.h"
#include "titlebar/titlebarPart.h"
#include "parts/sidebar/sidebarPart.h"

// ADS（vendored）：拖动落点判定与 pin 时需要 dock 类型与区域枚举。
#include "../../../3rdparty/ads/src/DockAreaWidget.h"
#include "../../../3rdparty/ads/src/DockManager.h"
#include "../../../3rdparty/ads/src/DockWidget.h"
#include "../../../3rdparty/ads/src/DockWidgetTab.h"

#include <algorithm>

#include "product.h"

#include <QApplication>
#include <QFile>
#include <QIcon>
#include "workbench/services/themes/browser/workbenchThemeService.h"
#include <QLayoutItem>
#include <QMouseEvent>
#include <QPainter>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

namespace {
// 图标一律走 ThemeIcon + 主题 token（`WorkbenchThemeService::iconFor`），
// SVG 里写死的浅色灰在深色主题下几乎不可见（[W5]）。
QIcon activityIcon(const QString &name)
{
    return nextpilot::plotscope::workbench::WorkbenchThemeService::iconFor({name});
}
} // namespace

namespace nextpilot::plotscope::workbench {

// ---- ActivityBarCompositeBar：竖条控件本体（基准 activitybarPart.ts 内的 composite bar 宿主）----

ActivityBarCompositeBar::ActivityBarCompositeBar(QWidget *parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("ps.activityBar"));
    setFixedWidth(48);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    setStyleSheet(
        QStringLiteral("QToolButton{border:0;border-left:2px solid transparent;border-radius:0;background:transparent;}"
                       "QToolButton:hover{background:palette(midlight);}"
                       // 选中态不铺底：基准只看左侧 2px 的 activeBorder 与图标高亮，
                       // 铺 palette(base) 会在活动栏底上现出一块编辑器色方块。
                       "QToolButton:checked{background:transparent;border-left:2px solid palette(highlight);}"));

    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(4, 6, 4, 6);
    m_layout->setSpacing(4);

    // 条目容器（VSCode compositebar）：本体透明，竖条底色由本类绘制。
    m_bar = new CompositeBar(Qt::Vertical, this);
    m_bar->setStyleSheet(QStringLiteral("background:transparent;"));
    m_layout->addWidget(m_bar, 1);
    connect(m_bar, &CompositeBar::activated, this, [this](const QString &id) {
        setActiveActivity(id);
        Q_EMIT activityActivated(id);
    });

    // ADS 的页签拖动是内部状态机，不走 QDrag；这里观察全局鼠标事件，
    // 在指针落到 Activity Bar 时把被拖 dock 交给外壳重新挂载。
    qApp->installEventFilter(this);
}

bool ActivityBarCompositeBar::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress)
    {
        auto *me = static_cast<QMouseEvent *>(event);
        if (me->button() != Qt::LeftButton)
            return false;
        m_dragDock = nullptr;
        m_dragging = false;
        QWidget *w = qobject_cast<QWidget *>(watched);
        if (!w)
            w = QApplication::widgetAt(me->globalPosition().toPoint());
        while (w)
        {
            if (auto *tab = qobject_cast<ads::CDockWidgetTab *>(w))
            {
                m_dragDock = tab->dockWidget();
                break;
            }
            if (auto *area = qobject_cast<ads::CDockAreaWidget *>(w))
            {
                m_dragDock = area->currentDockWidget();
                break;
            }
            w = w->parentWidget();
        }
        if (m_dragDock)
            m_pressPos = me->globalPosition().toPoint();
        return false;
    }
    if (event->type() == QEvent::MouseMove && m_dragDock)
    {
        auto *me = static_cast<QMouseEvent *>(event);
        if ((me->buttons() & Qt::LeftButton) &&
            (me->globalPosition().toPoint() - m_pressPos).manhattanLength() >= QApplication::startDragDistance())
            m_dragging = true;
        return false;
    }
    if (event->type() == QEvent::MouseButtonRelease && m_dragDock)
    {
        auto *me = static_cast<QMouseEvent *>(event);
        const QPoint global = me->globalPosition().toPoint();
        const bool overBar = rect().contains(mapFromGlobal(global));
        QPointer<ads::CDockWidget> dock = m_dragDock;
        const QString target = overBar ? activityAt(global) : QString();
        const bool dropped = overBar && m_dragging;
        m_dragDock = nullptr;
        m_dragging = false;
        if (dropped)
        {
            // 等 ADS 先处理完自己的 release，再移动 dock，避免和拖动状态机抢生命周期。
            QTimer::singleShot(0, this, [this, dock, target]() {
                if (dock)
                    Q_EMIT dockDropped(dock, target);
            });
        }
        return false;
    }
    return false;
}

void ActivityBarCompositeBar::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    const QColor background = m_background.isValid() ? m_background : palette().color(QPalette::Window);
    painter.fillRect(rect(), background);
    painter.fillRect(QRect(width() - 1, 0, 1, height()), palette().color(QPalette::Mid));
}

void ActivityBarCompositeBar::setBackgroundColor(const QColor &color)
{
    if (m_background == color)
        return;
    m_background = color;
    update();
}

void ActivityBarCompositeBar::setActivities(const QList<ActivityItem> &activities)
{
    // 重建前记住徽标：模块重声明不该把未读数清零。
    QHash<QString, int> badges;
    for (const QString &id : m_bar->itemIds())
        badges.insert(id, m_bar->badge(id));

    m_bar->clearItems();
    if (m_settings)
    {
        m_layout->removeWidget(m_settings);
        m_settings->deleteLater();
        m_settings = nullptr;
    }

    for (const ActivityItem &spec : activities)
    {
        m_bar->addItem(spec.id, spec.label, spec.icon, QStringLiteral("activity.") + spec.id);
        m_bar->setBadge(spec.id, badges.value(spec.id, 0));
    }

    // 设置固定在底部，不计入 activity 顺序（基准 activitybarPart.ts 的设置入口）。
    m_settings = new QToolButton(this);
    m_settings->setObjectName(QStringLiteral("activity.settings"));
    m_settings->setToolTip(QStringLiteral("设置"));
    m_settings->setIcon(activityIcon(QStringLiteral("settings")));
    m_settings->setIconSize(QSize(24, 24));
    m_settings->setFixedSize(40, 40);
    m_settings->setAutoRaise(true);
    connect(m_settings, &QToolButton::clicked, this, &ActivityBarCompositeBar::settingsRequested);
    m_layout->addWidget(m_settings, 0, Qt::AlignHCenter);

    QStringList ids = m_bar->itemIds();
    if (!m_activeId.isEmpty() && ids.contains(m_activeId))
        setActiveActivity(m_activeId);
    else if (!ids.isEmpty())
        setActiveActivity(ids.first());
}

void ActivityBarCompositeBar::setActiveActivity(const QString &id)
{
    if (!m_bar->itemIds().contains(id))
        return;
    m_activeId = id;
    m_bar->setActiveId(id);
}

QStringList ActivityBarCompositeBar::activityIds() const { return m_bar->itemIds(); }

void ActivityBarCompositeBar::setBadge(const QString &id, int count) { m_bar->setBadge(id, count); }

int ActivityBarCompositeBar::badge(const QString &id) const { return m_bar->badge(id); }

QString ActivityBarCompositeBar::activityAt(const QPoint &globalPos) const { return m_bar->itemAt(globalPos); }

// ---- ActivitybarPart：编排部件（基准 activitybarPart.ts 的 ActivitybarPart）----

ActivitybarPart::ActivitybarPart() : Part(QStringLiteral("workbench.activitybar")) {}

void ActivitybarPart::attachWorkbench(Layout *layout, SidebarPart *sidebar, BrowserTitlebarPart *ribbon)
{
    m_layout = layout;
    m_sidebar = sidebar;
    m_ribbon = ribbon;
}

QList<nextpilot::plotscope::workbench::ActivityItem> ActivitybarPart::activities() const
{
    QList<nextpilot::plotscope::workbench::ActivityItem> out;
    if (!m_views)
        return out;
    for (const auto &c : m_views->containersIn(QStringLiteral("activitybar")))
    {
        nextpilot::plotscope::workbench::ActivityItem spec;
        spec.id = c.id;
        spec.label = c.title;
        spec.icon = c.icon;
        spec.order = c.order;
        spec.provider = c.owner;
        out.append(spec);
    }
    return out;
}

nextpilot::plotscope::workbench::IViewContainer ActivitybarPart::activityBinding(const QString &id) const
{
    // 以注册表为准，不缓存容器声明：owner 卸载/重声明后不会返回脏绑定。
    return m_views ? m_views->containerForId(id) : nextpilot::plotscope::workbench::IViewContainer{};
}

nextpilot::plotscope::workbench::ActivityItem ActivitybarPart::activitySpec(const QString &id) const
{
    for (const auto &spec : activities())
        if (spec.id == id)
            return spec;
    return nextpilot::plotscope::workbench::ActivityItem{};
}

void ActivitybarPart::rebuild()
{
    if (!m_bar)
        return;
    QList<nextpilot::plotscope::workbench::ActivityItem> specs = activities();
    const QStringList &order = m_order;
    if (!order.isEmpty())
    {
        QList<nextpilot::plotscope::workbench::ActivityItem> ordered;
        QStringList orderedIds;
        for (const QString &id : order)
            for (const auto &spec : specs)
                if (spec.id == id && !orderedIds.contains(id))
                {
                    ordered.append(spec);
                    orderedIds << id;
                }
        for (const auto &spec : specs)
            if (!orderedIds.contains(spec.id))
            {
                ordered.append(spec);
                orderedIds << spec.id;
            }
        specs = ordered;
    }

    m_bar->setActivities(specs);
    if (specs.isEmpty())
        return;

    QString active = m_activeActivity;
    if (active.isEmpty() ||
        std::none_of(specs.cbegin(), specs.cend(), [&active](const auto &s) { return s.id == active; }))
        active = specs.first().id;
    m_activeActivity = active;
    m_bar->setActiveActivity(active);
    // 重建只同步视图显隐，不触发 Activity 的中央面板请求；
    // 否则启动装配阶段会把脚本编辑器提前创建出来。
    syncViews(active);
}

QString ActivitybarPart::activityForPanel(const QString &pageKey) const
{
    if (hasViewActivity(pageKey))
        return viewActivity(pageKey);
    if (m_views)
        for (const auto &container : m_views->containersIn(QStringLiteral("activitybar")))
            if (container.panelTypes.contains(pageKey))
                return container.id;
    return m_activeActivity;
}

void ActivitybarPart::syncViews(const QString &activityId)
{
    if (!m_layout || !m_sidebar)
        return;
    bool leftHasActivity = false;
    for (const QString &id : m_sidebar->pageKeys())
        if (activityForPanel(id) == activityId)
            leftHasActivity = true;
    // 视图可能已被拖到右槽/底槽或浮动：Activity 点击要在它当前所在位置聚焦，
    // 不能只认左槽。
    for (auto it = m_layout->dockByKey().constBegin(); it != m_layout->dockByKey().constEnd(); ++it)
    {
        if (activityForPanel(it.key()) != activityId)
            continue;
        // 显隐一律走 Layout::setPageVisible：它会先把"停靠区已销毁"的 dock 挂回原位，
        // 直接 toggleView(true) 会得到浮动窗口（[W14]）。
        m_layout->setPageVisible(it.key(), true);
    }
    for (const QString &id : m_sidebar->pageKeys())
    {
        ads::CDockWidget *dock = m_layout->dockByKey().value(id, nullptr);
        if (!dock)
            continue;
        if (!m_sidebar->visible() || m_sidebar->isCollapsed(id))
            m_layout->setPageVisible(id, false);
        else if (activityForPanel(id) == activityId)
            m_layout->setPageVisible(id, true);
        else if (leftHasActivity)
            m_layout->setPageVisible(id, false);
    }
}

bool ActivitybarPart::activate(const QString &activityId, RibbonSync sync)
{
    const auto spec = activitySpec(activityId);
    if (spec.id.isEmpty())
        return false;
    const auto binding = activityBinding(activityId);
    // 切回被关掉的视图：ADS 隐藏页签会把 dock 从停靠区摘走，dockByKey 里随即失联，
    // 只靠 syncViews 的 toggleView(true) 恢复不了（[W14] 活动栏点击不切换）。
    // 按 VSCode 口径先 openView 补建实例（已开则内部复用），再由 syncViews 定显隐。
    if (m_views && m_layout)
    {
        for (const QString &viewId : binding.panelTypes)
            if (!m_layout->pageDock(viewId))
                m_views->openView(viewId);
        if (m_sidebar)
            for (const QString &viewId : m_sidebar->pageKeys())
                if (activityForPanel(viewId) == activityId && !m_layout->pageDock(viewId))
                    m_views->openView(viewId);
    }
    m_activeActivity = activityId;
    if (m_bar)
        m_bar->setActiveActivity(activityId);
    syncViews(activityId);
    if (sync == RibbonSync::Yes && !binding.ribbonPage.isEmpty() && m_ribbon)
        m_ribbon->setRibbonPage(binding.ribbonPage);
    notifyActivated(spec);
    return true;
}

void ActivitybarPart::applyDockFeatures(ads::CDockWidget *dock)
{
    if (!dock)
        return;
    // 视图页签不可关闭：侧栏/面板/辅助栏的显隐由命令承载（toggleSidebarVisibility /
    // togglePanel / toggleAuxiliaryBar 与 Ribbon 视图页勾选项），标题栏不该长出 ×。
    // 配合 DockManager 的 ActiveTabHasCloseButton，实现"× 只出现在编辑器页签"：
    // 全局开关只在可关闭的页签上生效。
    dock->setFeature(ads::CDockWidget::DockWidgetClosable, false);
    dock->setFeature(ads::CDockWidget::DockWidgetMovable, true);
    dock->setFeature(ads::CDockWidget::DockWidgetFloatable, true);
}

QString ActivitybarPart::pageKeyOf(ads::CDockWidget *dock) const
{
    if (!dock || !m_layout)
        return QString();
    for (auto it = m_layout->dockByKey().constBegin(); it != m_layout->dockByKey().constEnd(); ++it)
        if (it.value() == dock)
            return it.key();
    return QString();
}

bool ActivitybarPart::pinView(ads::CDockWidget *dock, const QString &activityId)
{
    if (!dock || !m_layout || !m_layout->dock() || !m_bar || !m_sidebar)
        return false;
    QString pageKey = pageKeyOf(dock);
    if (pageKey.isEmpty())
    {
        pageKey = dock->objectName();
        if (pageKey.isEmpty())
            return false;
        m_layout->dockByKey().insert(pageKey, dock);
    }

    QString target = activityId;
    if (!activityId.isEmpty() && activitySpec(activityId).id.isEmpty())
        return false;
    bool created = false;
    if (target.isEmpty())
    {
        target = QStringLiteral("view.") + pageKey;
        created = true;
    }
    setViewActivity(pageKey, target);

    // 拖到 Activity Bar = 该视图归入对应容器，并回到 Primary Side Bar。
    using nextpilot::plotscope::workbench::ViewContainerLocation;
    ads::CDockAreaWidget *leftArea = m_layout->lastArea().value(ViewContainerLocation::Sidebar).data();
    ads::CDockAreaWidget *newArea = nullptr;
    if (leftArea)
        newArea = m_layout->dock()->addDockWidgetTabToArea(dock, leftArea);
    else
        newArea = m_layout->dock()->addDockWidget(ads::LeftDockWidgetArea, dock);
    if (newArea)
    {
        newArea->setAllowedAreas(ads::LeftDockWidgetArea | ads::RightDockWidgetArea | ads::BottomDockWidgetArea);
        m_layout->lastArea().insert(ViewContainerLocation::Sidebar, newArea);
        if (!m_layout->panels().contains(ViewContainerLocation::Sidebar))
            m_layout->panels().insert(ViewContainerLocation::Sidebar, dock);
    }

    for (auto it = m_layout->docksByArea().begin(); it != m_layout->docksByArea().end(); ++it)
        it.value().removeAll(dock);
    m_layout->docksByArea()[ViewContainerLocation::Sidebar].append(dock);
    m_layout->panels().insert(ViewContainerLocation::Sidebar, dock);
    if (!m_sidebar->isLeftPage(pageKey))
        m_sidebar->registerPage(pageKey);
    m_sidebar->setCollapsed(pageKey, false);

    m_activeActivity = target;
    if (m_bar)
        m_bar->setActiveActivity(target);
    dock->toggleView(true);
    Layout::activateDock(dock);
    if (created)
        rebuild();
    else
        syncViews(target);
    return true;
}

void ActivitybarPart::notifyActivated(const nextpilot::plotscope::workbench::ActivityItem &spec) const
{
    if (m_activatedHandler)
        m_activatedHandler(spec);
}

void ActivitybarPart::attach(ActivityBarCompositeBar *bar)
{
    if (bar)
        m_bar = bar;
}

void ActivitybarPart::setBadge(const QString &activityId, int count)
{
    if (m_bar)
        m_bar->setBadge(activityId, count);
}

int ActivitybarPart::badge(const QString &activityId) const { return m_bar ? m_bar->badge(activityId) : 0; }

QStringList ActivitybarPart::activityIds() const { return m_bar ? m_bar->activityIds() : QStringList(); }

void ActivitybarPart::setBarVisible(bool visible)
{
    m_visible = visible;
    if (m_bar)
        m_bar->setVisible(visible);
}

QWidget *ActivitybarPart::createContent(QWidget *parent)
{
    Q_UNUSED(parent);
    return m_bar;
}

} // namespace nextpilot::plotscope::workbench
