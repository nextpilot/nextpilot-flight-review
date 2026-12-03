#include "workbench/common/views/ViewProviderRegistry.h"

namespace nextpilot::plotscope::workbench {

bool ViewProviderRegistry::add(const QString &viewId, ViewFactory factory, const QString &owner)
{
    if (viewId.isEmpty() || !factory)
        return false;
    // 先到者为准：工作台可多次启动，同一 provider 重复注册不改工厂，按成功处理。
    if (m_providers.contains(viewId))
        return true;
    m_providers.insert(viewId, ProviderEntry{std::move(factory), owner});
    return true;
}

int ViewProviderRegistry::unregisterOwner(const QString &owner)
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

const ViewProviderRegistry::ProviderEntry *ViewProviderRegistry::provider(const QString &viewId) const
{
    auto it = m_providers.constFind(viewId);
    return it == m_providers.constEnd() ? nullptr : &it.value();
}

QWidget *ViewProviderRegistry::create(const QString &viewId, workbench::Workbench &workbench, ICommands &executor,
                                      QWidget *parent) const
{
    const ProviderEntry *e = provider(viewId);
    return e ? e->factory(workbench, executor, parent) : nullptr;
}

} // namespace nextpilot::plotscope::workbench
