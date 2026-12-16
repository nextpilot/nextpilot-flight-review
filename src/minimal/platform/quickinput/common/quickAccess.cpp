#include "platform/quickinput/common/quickAccess.h"

namespace nextpilot::plotscope::workbench {

// ---- QuickAccessRegistry（对位基准 quickAccess.ts:242）----

QuickAccessRegistry &QuickAccessRegistry::instance()
{
    static QuickAccessRegistry self;
    return self;
}

std::unique_ptr<IDisposable>
QuickAccessRegistry::registerQuickAccessProvider(const IQuickAccessProviderDescriptor &provider)
{
    if (provider.prefix.isEmpty())
    {
        m_defaultProvider = provider;
        m_hasDefault = true;
    }
    else
    {
        m_providers.push_back(provider);
        // 对位基准：前缀长的优先（'ext install' 胜过 'ext'）。
        std::stable_sort(m_providers.begin(), m_providers.end(),
                         [](const IQuickAccessProviderDescriptor &a, const IQuickAccessProviderDescriptor &b) {
                             return a.prefix.size() > b.prefix.size();
                         });
    }
    const QString prefix = provider.prefix;
    return nextpilot::plotscope::base::toDisposable([this, prefix]() {
        if (prefix.isEmpty())
        {
            m_defaultProvider = {};
            m_hasDefault = false;
        }
        else
        {
            // registry 是进程级：多个宿主可登记同前缀，撤销只收回本次登记的那一条（栈顶匹配）。
            for (int i = m_providers.size() - 1; i >= 0; --i)
                if (m_providers[i].prefix == prefix)
                {
                    m_providers.removeAt(i);
                    break;
                }
        }
    });
}

QList<IQuickAccessProviderDescriptor> QuickAccessRegistry::getQuickAccessProviders()
{
    QList<IQuickAccessProviderDescriptor> result;
    for (const auto &provider : m_providers)
        if (!provider.when || provider.when())
            result.push_back(provider);
    if (m_hasDefault && (!m_defaultProvider.when || m_defaultProvider.when()))
        result.push_front(m_defaultProvider);
    return result;
}

const IQuickAccessProviderDescriptor *QuickAccessRegistry::getQuickAccessProvider(const QString &prefix)
{
    if (!prefix.isEmpty())
        for (const auto &provider : m_providers)
            if (prefix.startsWith(provider.prefix) && (!provider.when || provider.when()))
                return &provider;
    return m_hasDefault ? &m_defaultProvider : nullptr;
}

void QuickAccessRegistry::clear()
{
    m_providers.clear();
    m_defaultProvider = {};
    m_hasDefault = false;
}

} // namespace nextpilot::plotscope::workbench
