#include "InstantiationService.h"

namespace nextpilot::plotscope::instantiation {

InstantiationService::InstantiationService(std::shared_ptr<ServiceCollection> services, bool strict,
                                           InstantiationService *parent)
    : m_services(services ? std::move(services) : std::make_shared<ServiceCollection>()), m_strict(strict),
      m_parent(parent)
{
    // 基准构造的全部动作：把自己登记进集合。
    m_services->set(kInstantiationServiceId, static_cast<IInstantiationService *>(this));
}

InstantiationService::~InstantiationService()
{
    if (m_parent)
        m_parent->m_children.removeOne(this);
    dispose();
}

void InstantiationService::dispose()
{
    if (m_disposed)
        return;
    m_disposed = true;
    // 基准先 dispose children，再释放本容器造的实例。
    for (InstantiationService *child : m_children)
        child->dispose();
    m_children.clear();
    // 逆创建序释放：QHash 的迭代序不稳定，而服务析构会在 dispose 里反注册自己
    // （如 ExtensionService 析构时摘掉扩展命令）。后建的服务可能依赖先建的服务，
    // 必须先销毁才能保证析构期访问的依赖仍存活。
    for (int i = m_createdOrder.size() - 1; i >= 0; --i)
    {
        auto it = m_created.find(m_createdOrder.at(i));
        if (it != m_created.end())
        {
            if (it.value().second && it.value().first)
                it.value().second->destroyRaw(it.value().first);
            m_created.erase(it);
        }
    }
    m_createdOrder.clear();
    m_created.clear();
}

void *InstantiationService::getOrCreateServiceInstance(const QString &id, const QString &typeTag) const
{
    // 基准 `_getServiceInstanceOrDescriptor`：先查本集合，未命中回父容器。
    auto it = m_services->m_entries.find(id);
    if (it == m_services->m_entries.end())
    {
        if (m_parent)
            return m_parent->getOrCreateServiceInstance(id, typeTag);
        appendDiagnostic(m_strict ? QStringLiteral("accessor: service not registered '%1' (strict)").arg(id)
                                  : QStringLiteral("accessor: service not registered '%1'").arg(id));
        return nullptr;
    }

    ServiceCollection::Entry &e = it.value();
    if (!typeTag.isEmpty() && !e.typeTag.isEmpty() && e.typeTag != typeTag)
    {
        appendDiagnostic(QStringLiteral("accessor: type tag mismatch '%1'").arg(id));
        return nullptr;
    }
    if (e.instance)
        return e.instance;
    if (!e.descriptor)
    {
        appendDiagnostic(QStringLiteral("accessor: entry has neither instance nor descriptor '%1'").arg(id));
        return nullptr;
    }
    if (m_activeInstantiations.contains(id))
    {
        appendDiagnostic(QStringLiteral("accessor: recursive instantiation of '%1'").arg(id));
        return nullptr;
    }

    m_activeInstantiations.insert(id);
    void *created = e.descriptor->createRaw(accessor());
    m_activeInstantiations.remove(id);
    if (!created)
    {
        appendDiagnostic(QStringLiteral("accessor: descriptor produced null (id=%1)").arg(id));
        return nullptr;
    }
    e.instance = created;
    m_created.insert(id, {created, e.descriptor});
    m_createdOrder.append(id);
    return created;
}

ServicesAccessor InstantiationService::accessor() const
{
    return ServicesAccessor(
        [this](const QString &id, const QString &typeTag) { return getOrCreateServiceInstance(id, typeTag); });
}

void *InstantiationService::createInstanceRaw(const IDescriptor &descriptor)
{
    return createInstanceRaw(descriptor, accessor());
}

void *InstantiationService::createInstanceRaw(const IDescriptor &descriptor, const ServicesAccessor &acc)
{
    return descriptor.createRaw(acc);
}

std::unique_ptr<IInstantiationService> InstantiationService::createChild(const ServiceCollection &services)
{
    // 基准 `createChild(services, store?)`：子容器拿调用方给的集合，父容器只做回退。
    auto owned = std::make_shared<ServiceCollection>(services);
    auto child = std::make_unique<InstantiationService>(owned, m_strict, this);
    m_children.append(child.get());
    return child;
}

QStringList InstantiationService::diagnostics() const { return m_diagnostics; }

void InstantiationService::appendDiagnostic(const QString &msg) const { m_diagnostics.append(msg); }

} // namespace nextpilot::plotscope::instantiation
