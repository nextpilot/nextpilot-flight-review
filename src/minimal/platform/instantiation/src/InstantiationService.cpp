#include "InstantiationService.h"

#include <QVector>
#include <algorithm>

namespace nextpilot::plotscope::instantiation {

InstantiationService::InstantiationService(InstantiationService *parent) : m_parent(parent) {}

InstantiationService::~InstantiationService()
{
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it)
    {
        if (it.value().ownsInstance && it.value().descriptor && it.value().instance)
            it.value().descriptor->destroyRaw(it.value().instance);
    }
}

void InstantiationService::registerSingleton(const QString &id, void *instance, const QString &owner, int version,
                                             const QString &typeTag)
{
    if (id.isEmpty())
    {
        appendDiagnostic(QStringLiteral("registerSingleton: empty id (owner=%1)").arg(owner));
        return;
    }
    if (instance == nullptr)
    {
        appendDiagnostic(QStringLiteral("registerSingleton: null instance (id=%1 owner=%2)").arg(id, owner));
        return;
    }
    if (m_entries.contains(id))
    {
        const Entry &old = m_entries.value(id);
        appendDiagnostic(QStringLiteral("registerSingleton: duplicate id '%1' (old owner=%2, "
                                        "new owner=%3) -> rejected, kept old")
                             .arg(id, old.owner, owner));
        return;
    }
    Entry e;
    e.instance = instance;
    e.owner = owner;
    e.version = version;
    e.typeTag = typeTag;
    e.seq = ++m_seq;
    m_entries.insert(id, e);
}

void InstantiationService::unregisterOwner(const QString &owner)
{
    QVector<QPair<int, QString>> ordered;
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it)
        if (it.value().owner == owner)
            ordered.append(qMakePair(it.value().seq, it.key()));

    std::sort(ordered.begin(), ordered.end(),
              [](const QPair<int, QString> &a, const QPair<int, QString> &b) { return a.first > b.first; });

    for (const auto &kv : ordered)
        if (m_entries.remove(kv.second) > 0)
            m_removedLog.append(kv.second);
}

bool InstantiationService::unregister(const QString &id) { return m_entries.remove(id) > 0; }

ServicesAccessor InstantiationService::accessor() const
{
    return ServicesAccessor([this](const QString &id, const QString &typeTag) -> void * {
        const Entry *e = findEntry(id);
        if (!e)
        {
            appendDiagnostic(QStringLiteral("accessor: missing id '%1'").arg(id));
            return nullptr;
        }
        if (e->typeTag != typeTag)
        {
            appendDiagnostic(QStringLiteral("accessor: typeTag mismatch for '%1' (got '%2', expected '%3')")
                                 .arg(id, e->typeTag, typeTag));
            return nullptr;
        }
        return e->instance;
    });
}

void *InstantiationService::createInstanceRaw(const IDescriptor &descriptor) { return descriptor.createRaw(); }

std::unique_ptr<IInstantiationService> InstantiationService::createChild(const ServiceCollection &services)
{
    auto child = std::make_unique<InstantiationService>(this);
    for (auto it = services.entries().cbegin(); it != services.entries().cend(); ++it)
    {
        Entry e;
        e.owner = QStringLiteral("child");
        e.version = 1;
        e.typeTag = it.value().typeTag;
        e.seq = ++child->m_seq;
        e.descriptor = it.value().descriptor;
        e.instance = e.descriptor ? e.descriptor->createRaw() : it.value().instance;
        e.ownsInstance = e.descriptor && e.instance;
        if (e.instance == nullptr)
            child->appendDiagnostic(QStringLiteral("createChild: descriptor produced null (id=%1)").arg(it.key()));
        child->m_entries.insert(it.key(), e);
    }
    return child;
}

const InstantiationService::Entry *InstantiationService::findEntry(const QString &id) const
{
    auto it = m_entries.constFind(id);
    if (it != m_entries.cend())
        return &it.value();
    return m_parent ? m_parent->findEntry(id) : nullptr;
}

void *InstantiationService::getServiceUnchecked(const QString &id) const
{
    const Entry *e = findEntry(id);
    return e ? e->instance : nullptr;
}

QStringList InstantiationService::ids() const
{
    QStringList out = m_entries.keys();
    if (m_parent)
        out.append(m_parent->ids());
    out.removeDuplicates();
    out.sort();
    return out;
}

QStringList InstantiationService::idsByOwner(const QString &owner) const
{
    QStringList out;
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it)
        if (it.value().owner == owner)
            out.append(it.key());
    out.sort();
    return out;
}

QStringList InstantiationService::diagnostics() const { return m_diagnostics; }

void InstantiationService::appendDiagnostic(const QString &msg) const { m_diagnostics.append(msg); }

void InstantiationService::clear()
{
    m_entries.clear();
    m_diagnostics.clear();
    m_removedLog.clear();
    m_seq = 0;
}

} // namespace nextpilot::plotscope::instantiation
