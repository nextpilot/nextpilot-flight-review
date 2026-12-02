#include "workbench/common/views/ViewsRegistry.h"

#include <algorithm>

#include <QDebug>

namespace nextpilot::plotscope::workbench {

bool ViewsRegistry::validate(const ContributesDoc &doc, const QString &owner) const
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

void ViewsRegistry::declare(const ContributesDoc &doc, const QString &owner)
{
    if (owner.isEmpty())
        return;
    if (!m_ownerOrder.contains(owner))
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

QList<ContributedViewContainer> ViewsRegistry::containersOf(const QString &owner) const
{
    QList<ContributedViewContainer> out;
    for (const auto &c : m_containers)
        if (c.owner == owner)
            out.append(c);
    return out;
}

QList<ContributedView> ViewsRegistry::viewsOf(const QString &owner) const
{
    QList<ContributedView> out;
    for (const auto &v : m_views)
        if (v.owner == owner)
            out.append(v);
    return out;
}

QList<ContributedView> ViewsRegistry::viewsIn(const QString &containerId) const
{
    QList<ContributedView> out;
    for (const auto &v : m_views)
        if (v.container == containerId)
            out.append(v);
    std::stable_sort(out.begin(), out.end(), [](const ContributedView &a, const ContributedView &b) {
        if (a.order != b.order)
            return a.order < b.order;
        return a.id < b.id;
    });
    return out;
}

} // namespace nextpilot::plotscope::workbench
