#include "ExtensionService.h"

#include <algorithm>

namespace nextpilot::plotscope::workbench {

ExtensionService::ExtensionService(nextpilot::plotscope::instantiation::InstantiationService &services)
    : m_services(services)
{
}

ExtensionService::~ExtensionService()
{
    // 按激活逆序反激活，确保扩展注册的命令/回调在容器销毁前撤销。
    // 反激活失败时也摘除 id，保证析构循环收敛。
    while (!m_activatedOrder.isEmpty())
    {
        const QString extensionId = m_activatedOrder.constLast();
        if (!deactivateExtension(extensionId))
            m_activatedOrder.removeAll(extensionId);
    }
}

bool ExtensionService::registerExtension(const ExtensionDescription &description, ExtensionFactory factory)
{
    if (description.identifier.isEmpty() || !factory || m_entries.find(description.identifier) != m_entries.end())
        return false;
    Entry entry;
    entry.description = description;
    entry.factory = std::move(factory);
    m_entries.emplace(description.identifier, std::move(entry));
    m_order.append(description.identifier);
    return true;
}

bool ExtensionService::matchesActivationEvent(const ExtensionDescription &description, const QString &event) const
{
    for (const QString &candidate : description.activationEvents)
        if (candidate == QStringLiteral("*") || candidate == event)
            return true;
    return false;
}

bool ExtensionService::activateExtension(const QString &extensionId, const QStringList &disabledIds,
                                         QSet<QString> &stack, QHash<QString, QString> &skipped)
{
    auto it = m_entries.find(extensionId);
    if (it == m_entries.end())
    {
        skipped.insert(extensionId, QStringLiteral("未登记"));
        return false;
    }
    if (disabledIds.contains(extensionId))
    {
        skipped.insert(extensionId, QStringLiteral("已禁用"));
        return false;
    }
    if (it->second.instance)
        return true;
    if (stack.contains(extensionId))
    {
        skipped.insert(extensionId, QStringLiteral("依赖环"));
        return false;
    }

    stack.insert(extensionId);
    for (const QString &dependency : it->second.description.dependencies)
        if (!activateExtension(dependency, disabledIds, stack, skipped))
        {
            stack.remove(extensionId);
            // 保留最早、最具体的原因（例如依赖环），不被泛化的“依赖未激活”覆盖。
            if (!skipped.contains(extensionId))
                skipped.insert(extensionId, QStringLiteral("依赖未激活: %1").arg(dependency));
            return false;
        }

    std::unique_ptr<IWorkbenchContribution> instance(it->second.factory());
    if (!instance)
    {
        stack.remove(extensionId);
        skipped.insert(extensionId, QStringLiteral("工厂返回空"));
        return false;
    }

    instance->initialize(m_services);
    it->second.instance = std::move(instance);
    m_activatedOrder.append(extensionId);
    stack.remove(extensionId);
    return true;
}

QHash<QString, QString> ExtensionService::activateByEvent(const QString &activationEvent,
                                                          const QStringList &disabledIds)
{
    QHash<QString, QString> skipped;
    QSet<QString> stack;
    for (const QString &extensionId : m_order)
    {
        auto it = m_entries.find(extensionId);
        if (it == m_entries.end() || !matchesActivationEvent(it->second.description, activationEvent))
            continue;
        (void)activateExtension(extensionId, disabledIds, stack, skipped);
    }
    return skipped;
}

bool ExtensionService::deactivateExtension(const QString &extensionId)
{
    auto it = m_entries.find(extensionId);
    if (it == m_entries.end() || !it->second.instance)
        return false;
    it->second.instance->dispose();
    it->second.instance.reset();
    m_activatedOrder.removeAll(extensionId);
    return true;
}

bool ExtensionService::isActivated(const QString &extensionId) const
{
    auto it = m_entries.find(extensionId);
    return it != m_entries.end() && it->second.instance != nullptr;
}

QStringList ExtensionService::getActivatedExtensions() const { return m_activatedOrder; }

QList<ExtensionDescription> ExtensionService::getExtensions() const
{
    QList<ExtensionDescription> out;
    for (const QString &id : m_order)
    {
        auto it = m_entries.find(id);
        if (it != m_entries.end())
            out.append(it->second.description);
    }
    return out;
}

} // namespace nextpilot::plotscope::workbench
