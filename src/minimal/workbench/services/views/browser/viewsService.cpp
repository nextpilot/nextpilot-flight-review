#include "viewsService.h"

#include "workbench.h"
#include "parts/activitybar/activitybarPart.h"
#include "parts/editor/editorPart.h"
#include "workbench/browser/layout.h"
#include "parts/sidebar/sidebarPart.h"
#include "workbench/common/views.h"

#include <algorithm>

#include <QMainWindow>

#include "../../../3rdparty/ads/src/DockWidget.h"

namespace nextpilot::plotscope::workbench {

using namespace nextpilot::plotscope::workbench;

ViewsService::ViewsService(ViewsRegistry &declarations, ViewProviderService &providers,
                           nextpilot::plotscope::workbench::Workbench &workbench, commands::ICommandService *executor,
                           Layout *layout, EditorPart *editor, SidebarPart *sidebar, ActivitybarPart *activitybar,
                           QMainWindow *window)
    : m_declarations(declarations), m_providers(providers), m_workbench(workbench), m_executor(executor),
      m_layout(layout), m_editor(editor), m_sidebar(sidebar), m_activitybar(activitybar), m_window(window)
{
}

QList<IViewContainer> ViewsService::containersIn(const QString &area) const
{
    QList<IViewContainer> out;
    for (const IViewContainer &c : m_declarations.allContainers())
    {
        if (c.area != area)
            continue;
        out.append(c);
    }
    std::stable_sort(out.begin(), out.end(), [](const IViewContainer &a, const IViewContainer &b) {
        return a.order != b.order ? a.order < b.order : a.id < b.id;
    });
    return out;
}

QList<IView> ViewsService::viewsInContainer(const QString &containerId) const
{
    QList<IView> out;
    for (const IView &view : m_declarations.viewsIn(containerId))
        if (viewVisible(view))
            out.append(view);
    return out;
}

bool ViewsService::viewVisible(const IView &view) const
{
    return view.when.isEmpty() || !m_whenEvaluator || m_whenEvaluator(view.when);
}

IViewContainer ViewsService::containerForId(const QString &containerId) const
{
    for (const IViewContainer &c : m_declarations.allContainers())
        if (c.id == containerId)
            return c;
    return IViewContainer{};
}

IView ViewsService::viewForId(const QString &viewId) const
{
    for (const IView &v : m_declarations.allViews())
        if (v.id == viewId)
            return v;
    return IView{};
}

std::unique_ptr<base::IDisposable> ViewsService::registerViewProvider(const QString &viewId, ViewFactory factory,
                                                                      const QString &owner)
{
    return m_providers.registerProvider(viewId, std::move(factory), owner);
}

int ViewsService::closeViewsOfOwner(const QString &owner)
{
    if (owner.isEmpty())
        return 0;
    int closed = 0;
    for (auto it = m_open.begin(); it != m_open.end();)
    {
        const IView view = viewForId(it.key());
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

// 对位基准 openView<T>(id, focus?)：C++ 同步承载，focus=true 时置前聚焦。
QWidget *ViewsService::openView(const QString &viewId, bool focus)
{
    if (viewId.isEmpty())
        return nullptr;
    // 已开复用：同一 viewId 有活实例 → 置前返回，不重复 dock。
    if (QWidget *existing = m_open.value(viewId))
    {
        if (focus && m_layout)
            m_layout->focusPanel(existing);
        return existing;
    }
    // 落区解析：view → 容器 → area（sidebar/auxiliary/bottom 可停靠；ribbon 页
    // 是声明式入口不走打开；未知 area 出诊断不猜）。
    const IView view = viewForId(viewId);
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
    const IViewContainer container = containerForId(view.container);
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
    QWidget *widget = m_providers.create(viewId, m_workbench, *m_executor, parent);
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
    if (focus && m_layout)
        m_layout->focusPanel(widget);
    return widget;
}

// 对位基准 closeView(id)：关闭单个已打开视图（撤 dock / 侧栏页 / 簿记）。
void ViewsService::closeView(const QString &viewId)
{
    auto it = m_open.find(viewId);
    if (it == m_open.end())
        return;
    if (m_layout)
        (void)m_layout->removeDock(viewId);
    if (m_sidebar && m_sidebar->isLeftPage(viewId))
        m_sidebar->unregisterPage(viewId);
    m_open.erase(it);
}

// 对位基准 isViewVisible(id)：已打开且 widget 存活即视为可见。
bool ViewsService::isViewVisible(const QString &viewId) const { return m_open.value(viewId) != nullptr; }

// 对位基准 getActiveViewWithId(id)：已打开的活实例（未打开返回 nullptr）。
QWidget *ViewsService::getActiveViewWithId(const QString &viewId) const { return m_open.value(viewId); }

// === IViewDescriptorService 实现（对位 VSCode 视图描述查询面，委托 m_declarations）===
QList<IViewContainer> ViewsService::viewContainers() const { return m_declarations.allContainers(); }

IViewContainer ViewsService::getViewContainerById(const QString &id) const { return containerForId(id); }

QList<IViewContainer> ViewsService::getViewContainersByLocation(ViewContainerLocation location) const
{
    return m_declarations.getViewContainers(location);
}

ViewContainerLocation ViewsService::getDefaultViewContainerLocation(const IViewContainer &container) const
{
    return toViewContainerLocation(container.area);
}

IView ViewsService::getViewDescriptorById(const QString &id) const { return viewForId(id); }

IViewContainer ViewsService::getViewContainerByViewId(const QString &viewId) const
{
    const IView view = viewForId(viewId);
    return view.owner.isEmpty() ? IViewContainer{} : containerForId(view.container);
}

ViewContainerLocation ViewsService::getViewLocationById(const QString &viewId) const
{
    const IViewContainer container = getViewContainerByViewId(viewId);
    return container.id.isEmpty() ? ViewContainerLocation::Sidebar : toViewContainerLocation(container.area);
}

} // namespace nextpilot::plotscope::workbench
