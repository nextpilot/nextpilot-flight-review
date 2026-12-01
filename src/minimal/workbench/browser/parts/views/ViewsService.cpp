#include "ViewsService.h"

#include "Workbench.h"
#include "parts/activitybar/ActivitybarPart.h"
#include "parts/editor/EditorPart.h"
#include "parts/Layout.h"
#include "parts/sidebar/SidebarPart.h"
#include "workbench/common/views/ViewRegistry.h"

#include <algorithm>

#include <QMainWindow>

#include "../../../3rdparty/ads/src/DockWidget.h"

namespace nextpilot::plotscope::workbench {

using namespace nextpilot::plotscope::workbench;

ViewsService::ViewsService(ViewRegistry &views, nextpilot::plotscope::workbench::Workbench &workbench,
                           nextpilot::plotscope::workbench::ICommands *executor, Layout *layout, EditorPart *editor,
                           SidebarPart *sidebar, ActivitybarPart *activitybar, QMainWindow *window)
    : m_views(views), m_workbench(workbench), m_executor(executor), m_layout(layout), m_editor(editor),
      m_sidebar(sidebar), m_activitybar(activitybar), m_window(window)
{
}

QList<ContributedViewContainer> ViewsService::containersIn(const QString &area) const
{
    QList<ContributedViewContainer> out;
    for (const ContributedViewContainer &c : m_views.allContainers())
    {
        if (c.area != area)
            continue;
        out.append(c);
    }
    std::stable_sort(out.begin(), out.end(), [](const ContributedViewContainer &a, const ContributedViewContainer &b) {
        return a.order != b.order ? a.order < b.order : a.id < b.id;
    });
    return out;
}

QList<ContributedView> ViewsService::viewsInContainer(const QString &containerId) const
{
    QList<ContributedView> out;
    for (const ContributedView &view : m_views.viewsIn(containerId))
        if (viewVisible(view))
            out.append(view);
    return out;
}

bool ViewsService::viewVisible(const ContributedView &view) const
{
    return view.when.isEmpty() || !m_whenEvaluator || m_whenEvaluator(view.when);
}

ContributedViewContainer ViewsService::containerForId(const QString &containerId) const
{
    for (const ContributedViewContainer &c : m_views.allContainers())
        if (c.id == containerId)
            return c;
    return ContributedViewContainer{};
}

ContributedView ViewsService::viewForId(const QString &viewId) const
{
    for (const ContributedView &v : m_views.allViews())
        if (v.id == viewId)
            return v;
    return ContributedView{};
}

bool ViewsService::registerViewProvider(const QString &viewId, ViewFactory factory, const QString &owner)
{
    return m_views.registerViewProvider(viewId, std::move(factory), owner);
}

int ViewsService::closeViewsOfOwner(const QString &owner)
{
    if (owner.isEmpty())
        return 0;
    int closed = 0;
    for (auto it = m_open.begin(); it != m_open.end();)
    {
        const ContributedView view = viewForId(it.key());
        if (view.owner != owner)
        {
            ++it;
            continue;
        }
        if (m_layout)
            (void)m_layout->removeDock(it.key());
        if (m_sidebar && m_sidebar->isLeftPage(it.key()))
            m_sidebar->unregisterPage(it.key());
        it = m_open.erase(it);
        ++closed;
    }
    return closed;
}

QWidget *ViewsService::openView(const QString &viewId)
{
    if (viewId.isEmpty())
        return nullptr;
    // 已开复用：同一 viewId 有活实例 → 置前返回，不重复 dock。
    if (QWidget *existing = m_open.value(viewId))
    {
        if (m_layout)
            m_layout->focusPanel(existing);
        return existing;
    }
    // 落区解析：view → 容器 → area（sidebar/auxiliary/bottom 可停靠；ribbon 页
    // 是声明式入口不走打开；未知 area 出诊断不猜）。
    const ContributedView view = viewForId(viewId);
    if (view.owner.isEmpty())
    {
        qWarning() << "openView: 未声明 view, viewId =" << viewId;
        return nullptr;
    }
    if (!viewVisible(view))
    {
        qWarning() << "openView: when 条件不满足, viewId =" << viewId << "when =" << view.when;
        return nullptr;
    }
    const ContributedViewContainer container = containerForId(view.container);
    ViewContainerLocation location;
    if (container.area == QLatin1String("sidebar"))
        location = ViewContainerLocation::Sidebar;
    else if (container.area == QLatin1String("auxiliaryBar") || container.area == QLatin1String("auxiliary"))
        location = ViewContainerLocation::AuxiliaryBar;
    else if (container.area == QLatin1String("panel") || container.area == QLatin1String("bottom"))
        location = ViewContainerLocation::Panel;
    else
    {
        qWarning() << "openView: 容器 area 不可停靠或未声明, viewId =" << viewId << "container =" << view.container
                   << "area =" << container.area;
        return nullptr;
    }
    // parent = 区域宿主（ADS dock 容器），不留浮窗再 reparent 的闪烁。
    QWidget *parent = m_layout ? m_layout->dockHost(m_window, m_editor) : m_window;
    if (!m_executor)
    {
        qWarning() << "openView: 未接执行器, viewId =" << viewId;
        return nullptr;
    }
    QWidget *widget = m_views.create(viewId, m_workbench, *m_executor, parent);
    if (!widget)
        return nullptr;
    if (m_layout)
    {
        m_layout->addDock(location, view.name, widget, view.icon, viewId);
        // 侧栏视图登记 + Activity 联动（打开视图不等于切 Activity，只能同步显隐）。
        if (location == ViewContainerLocation::Sidebar && m_sidebar)
        {
            m_sidebar->registerPage(viewId);
            ads::CDockWidget *placed = m_layout->pageDock(viewId);
            if (placed && (!m_sidebar->visible() || m_sidebar->isCollapsed(viewId)))
                placed->toggleView(false);
            else if (m_activitybar && !m_activitybar->activeActivity().isEmpty())
                m_activitybar->syncViews(m_activitybar->activeActivity());
        }
    }
    m_open.insert(viewId, widget);
    return widget;
}

} // namespace nextpilot::plotscope::workbench
