#include "parts/activitybar/ActivitybarPart.h"

#include "ActivityBar.h"
#include "IViewsService.h"
#include "Layout.h"
#include "titlebar/TitlebarPart.h"
#include "parts/sidebar/SidebarPart.h"

// ADS（vendored）：pin 时需要 dock 类型与区域枚举。
#include "../../../3rdparty/ads/src/DockAreaWidget.h"
#include "../../../3rdparty/ads/src/DockManager.h"
#include "../../../3rdparty/ads/src/DockWidget.h"

#include <algorithm>

#include "ProductConfiguration.h"

#include <QWidget>

namespace nextpilot::plotscope::workbench {

ActivitybarPart::ActivitybarPart() : Part(QStringLiteral("workbench.activitybar")) {}

void ActivitybarPart::attachWorkbench(Layout *layout, SidebarPart *sidebar, TitlebarPart *ribbon)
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

nextpilot::plotscope::workbench::ContributedViewContainer ActivitybarPart::activityBinding(const QString &id) const
{
    // 以注册表为准，不缓存容器声明：owner 卸载/重声明后不会返回脏绑定。
    return m_views ? m_views->containerForId(id) : nextpilot::plotscope::workbench::ContributedViewContainer{};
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
        it.value()->toggleView(true);
        Layout::activateDock(it.value());
    }
    for (const QString &id : m_sidebar->pageKeys())
    {
        ads::CDockWidget *dock = m_layout->dockByKey().value(id, nullptr);
        if (!dock)
            continue;
        if (!m_sidebar->visible() || m_sidebar->isCollapsed(id))
            dock->toggleView(false);
        else if (activityForPanel(id) == activityId)
            dock->toggleView(true);
        else if (leftHasActivity)
            dock->toggleView(false);
    }
}

bool ActivitybarPart::activate(const QString &activityId)
{
    const auto spec = activitySpec(activityId);
    if (spec.id.isEmpty())
        return false;
    const auto binding = activityBinding(activityId);
    m_activeActivity = activityId;
    if (m_bar)
        m_bar->setActiveActivity(activityId);
    syncViews(activityId);
    if (!binding.ribbonPage.isEmpty() && m_ribbon)
        m_ribbon->setRibbonPage(binding.ribbonPage);
    notifyActivated(spec);
    return true;
}

void ActivitybarPart::applyDockFeatures(ads::CDockWidget *dock)
{
    if (!dock)
        return;
    dock->setFeature(ads::CDockWidget::DockWidgetClosable, true);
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
    ads::CDockAreaWidget *leftArea = m_layout->lastArea().value(ViewContainerLocation::Sidebar, nullptr);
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

void ActivitybarPart::attach(ActivityBar *bar)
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
