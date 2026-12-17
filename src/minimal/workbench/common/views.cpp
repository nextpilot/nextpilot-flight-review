#include "views.h"

#include <algorithm>

#include <QDebug>

namespace nextpilot::plotscope::workbench {

namespace {

// 旧名 → 视图容器位置的一次性迁移表。
// 新增代码不写旧名；这张表只服务 JSON / IPC / 旧持久化读取边界。
const QHash<QString, ViewContainerLocation> &aliasMap()
{
    static const QHash<QString, ViewContainerLocation> map = {
        {QStringLiteral("dock.left"), ViewContainerLocation::Sidebar},
        {QStringLiteral("dock.right"), ViewContainerLocation::AuxiliaryBar},
        {QStringLiteral("dock.bottom"), ViewContainerLocation::Panel},
        {QStringLiteral("dock.diagnostics"), ViewContainerLocation::Panel},
        // 旧枚举名：
        {QStringLiteral("primarySidebar"), ViewContainerLocation::Sidebar},
        {QStringLiteral("secondarySidebar"), ViewContainerLocation::AuxiliaryBar},
        // 旧 area 词：
        {QStringLiteral("bottom"), ViewContainerLocation::Panel},
        {QStringLiteral("auxiliary"), ViewContainerLocation::AuxiliaryBar},
    };
    return map;
}

} // namespace

QString viewContainerLocationName(ViewContainerLocation location)
{
    switch (location)
    {
        case ViewContainerLocation::Sidebar: return QStringLiteral("sidebar");
        case ViewContainerLocation::Panel: return QStringLiteral("panel");
        case ViewContainerLocation::AuxiliaryBar: return QStringLiteral("auxiliaryBar");
    }
    return QStringLiteral("sidebar");
}

ViewContainerLocation toViewContainerLocation(const QString &name)
{
    const QString key = name.trimmed();
    if (key == QStringLiteral("sidebar"))
        return ViewContainerLocation::Sidebar;
    if (key == QStringLiteral("panel"))
        return ViewContainerLocation::Panel;
    if (key == QStringLiteral("auxiliaryBar"))
        return ViewContainerLocation::AuxiliaryBar;

    const QHash<QString, ViewContainerLocation> &aliases = aliasMap();
    const auto it = aliases.constFind(key);
    if (it != aliases.constEnd())
        return it.value();

    // 未知名兜底 Sidebar：activitybar / editor / canvas.* 均已退役（不是容器位置）。
    // 不做运行期白名单校验——枚举是编译期概念，边界只做降级。
    return ViewContainerLocation::Sidebar;
}

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {

bool ViewsRegistry::validate(const IExtensionContributions &doc, const QString &owner) const
{
    if (owner.isEmpty())
        return false;

    for (const auto &candidate : doc.viewContainers)
        for (const auto &existing : m_containers)
            if (!candidate.id.isEmpty() && candidate.id == existing.id && existing.owner != owner)
            {
                qWarning() << "ViewsRegistry::validate: viewContainer id 已被其他 owner 声明:" << candidate.id
                           << "existing=" << existing.owner << "new=" << owner;
                return false;
            }
    for (const auto &candidate : doc.views)
        for (const auto &existing : m_views)
            if (!candidate.id.isEmpty() && candidate.id == existing.id && existing.owner != owner)
            {
                qWarning() << "ViewsRegistry::validate: view id 已被其他 owner 声明:" << candidate.id
                           << "existing=" << existing.owner << "new=" << owner;
                return false;
            }
    return true;
}

void ViewsRegistry::declare(const IExtensionContributions &doc, const QString &owner)
{
    if (owner.isEmpty())
        return;
    // Registry 是进程级单例（对位 `Registry.as<IViewsRegistry>`），跨 Workbench 实例存活；
    // 每个窗口 startup 都会整份 declare 自己 owner。先撤该 owner 的旧声明再写入，保证
    // 同 owner 幂等（不留重复容器/视图），这是单例化必须配套的机制。
    undeclare(owner);
    m_ownerOrder.append(owner);
    for (auto c : doc.viewContainers)
    {
        c.owner = owner;
        m_containers.append(c);
    }
    for (auto v : doc.views)
    {
        v.owner = owner;
        m_views.append(v);
    }
}

void ViewsRegistry::undeclare(const QString &owner)
{
    m_ownerOrder.removeAll(owner);
    for (int i = m_containers.size() - 1; i >= 0; --i)
        if (m_containers.at(i).owner == owner)
            m_containers.removeAt(i);
    for (int i = m_views.size() - 1; i >= 0; --i)
        if (m_views.at(i).owner == owner)
            m_views.removeAt(i);
}

QList<IViewContainer> ViewsRegistry::containersOf(const QString &owner) const
{
    QList<IViewContainer> out;
    for (const auto &c : m_containers)
        if (c.owner == owner)
            out.append(c);
    return out;
}

QList<IView> ViewsRegistry::viewsOf(const QString &owner) const
{
    QList<IView> out;
    for (const auto &v : m_views)
        if (v.owner == owner)
            out.append(v);
    return out;
}

QList<IView> ViewsRegistry::viewsIn(const QString &containerId) const
{
    QList<IView> out;
    for (const auto &v : m_views)
        if (v.container == containerId)
            out.append(v);
    std::stable_sort(out.begin(), out.end(), [](const IView &a, const IView &b) {
        if (a.order != b.order)
            return a.order < b.order;
        return a.id < b.id;
    });
    return out;
}

// === 基准命名薄壳实现（对位 IViewContainersRegistry / IViewsRegistry）===
QList<IViewContainer> ViewsRegistry::getViewContainers(ViewContainerLocation location) const
{
    QList<IViewContainer> out;
    const QString area = viewContainerLocationName(location);
    for (const auto &c : m_containers)
        if (toViewContainerLocation(c.area) == location || c.area == area)
            out.append(c);
    return out;
}

IViewContainer ViewsRegistry::registerViewContainer(const IViewContainer &descriptor, ViewContainerLocation location,
                                                    const QString &owner)
{
    IViewContainer c = descriptor;
    c.owner = owner;
    if (c.area.isEmpty())
        c.area = viewContainerLocationName(location);
    m_containers.append(c);
    if (!m_ownerOrder.contains(owner))
        m_ownerOrder.append(owner);
    return c;
}

void ViewsRegistry::deregisterViewContainer(const IViewContainer &container, const QString &owner)
{
    for (int i = m_containers.size() - 1; i >= 0; --i)
        if (m_containers.at(i).id == container.id && (owner.isEmpty() || m_containers.at(i).owner == owner))
            m_containers.removeAt(i);
}

void ViewsRegistry::registerViews(const QList<IView> &views, const IViewContainer &container, const QString &owner)
{
    for (auto v : views)
    {
        v.container = container.id;
        v.owner = owner;
        m_views.append(v);
    }
    if (!m_ownerOrder.contains(owner))
        m_ownerOrder.append(owner);
}

void ViewsRegistry::deregisterViews(const QList<IView> &views, const IViewContainer &container)
{
    for (const auto &v : views)
        for (int i = m_views.size() - 1; i >= 0; --i)
            if (m_views.at(i).id == v.id && m_views.at(i).container == container.id)
                m_views.removeAt(i);
}

QList<IView> ViewsRegistry::getViews(const IViewContainer &container) const { return viewsIn(container.id); }

ViewsRegistry &viewsRegistry()
{
    // 对位 VSCode `Registry.as<IViewsRegistry>(Extensions.ViewsRegistry)`：进程级单例，
    // 全进程一张静态登记表，随模块加载，不随 Workbench 实例。
    static ViewsRegistry instance;
    return instance;
}

} // namespace nextpilot::plotscope::workbench

namespace nextpilot::plotscope::workbench {

std::unique_ptr<base::IDisposable> ViewProviderService::registerProvider(const QString &viewId, ViewFactory factory,
                                                                         const QString &owner)
{
    if (viewId.isEmpty() || !factory)
        return nullptr; // C++ 承载基准的"非法参数抛错"：以 nullptr 作失败信号，调用点已有 bool 判据

    // 幂等（破坏 headless 承载调整）：工作台可多次启动，同一 provider 重复注册不改工厂，
    // 返回空操作 disposable（非空，按成功处理）。基准 IWebviewViewService.register 对重复
    // viewType 抛错，但本仓无 Node/Electron 激活边界，多实例启停需要幂等，否则二次启动即崩。
    if (m_providers.contains(viewId))
        return base::toDisposable([] {});

    // 对位基准 webviewViewService.ts:106-117：存 resolver 后返回只删本次的 disposable。
    const quint64 token = m_nextToken++;
    m_providers.insert(viewId, ProviderEntry{std::move(factory), owner, token});
    auto disposable = base::toDisposable([this, viewId, token]() {
        auto it = m_providers.find(viewId);
        if (it != m_providers.end() && it.value().token == token)
            m_providers.erase(it);
    });
    // 对位基准 `_onNewResolverRegistered.fire({ viewType })`：本仓无等待唤醒的消费者，
    // 不造空事件（功能裁剪登记），但注册契约保持 IDisposable 形态。
    return disposable;
}

int ViewProviderService::unregisterOwner(const QString &owner)
{
    int removed = 0;
    for (auto it = m_providers.begin(); it != m_providers.end();)
    {
        if (it.value().owner == owner)
        {
            it = m_providers.erase(it);
            ++removed;
        }
        else
            ++it;
    }
    return removed;
}

const ViewProviderService::ProviderEntry *ViewProviderService::provider(const QString &viewId) const
{
    auto it = m_providers.constFind(viewId);
    return it == m_providers.constEnd() ? nullptr : &it.value();
}

QWidget *ViewProviderService::create(const QString &viewId, nextpilot::plotscope::workbench::Workbench &workbench,
                                     commands::ICommandService &executor, QWidget *parent) const
{
    const ProviderEntry *e = provider(viewId);
    return e ? e->factory(workbench, executor, parent) : nullptr;
}

} // namespace nextpilot::plotscope::workbench
