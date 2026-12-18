#include "extensionDescriptionRegistry.h"

#include <QDebug>
#include <QSet>

#include <algorithm>

namespace nextpilot::plotscope::workbench {

namespace {

SortBucket sortBucketOf(const IExtensionDescription &description)
{
    return description.isBuiltin ? SortBucket::Builtin : SortBucket::User;
}

} // namespace

// extensionDescriptionRegistry.ts:391。
int extensionCmp(const IExtensionDescription &a, const IExtensionDescription &b)
{
    const SortBucket aBucket = sortBucketOf(a);
    const SortBucket bBucket = sortBucketOf(b);
    if (aBucket != bBucket)
        return static_cast<int>(aBucket) - static_cast<int>(bBucket);

    const QString aKey = ExtensionIdentifier::toKey(a.identifier);
    const QString bKey = ExtensionIdentifier::toKey(b.identifier);
    if (aKey < bKey)
        return -1;
    if (aKey > bKey)
        return 1;
    return 0;
}

// extensionDescriptionRegistry.ts:414。
QList<IExtensionDescription> removeExtensions(const QList<IExtensionDescription> &arr, const QStringList &toRemove)
{
    ExtensionIdentifierSet toRemoveSet;
    for (const QString &id : toRemove)
        toRemoveSet.add(id);

    QList<IExtensionDescription> out;
    out.reserve(arr.size());
    for (const IExtensionDescription &description : arr)
        if (!toRemoveSet.has(description.identifier))
            out.append(description);
    return out;
}

ExtensionDescriptionRegistry::ExtensionDescriptionRegistry(const IActivationEventsReader &activationEventsReader,
                                                           QList<IExtensionDescription> extensionDescriptions)
    : m_activationEventsReader(activationEventsReader), m_extensionDescriptions(std::move(extensionDescriptions))
{
    initialize();
}

void ExtensionDescriptionRegistry::initialize()
{
    // 基准 :81：桶序（内置在前）与桶内名字序由 extensionCmp 决定。
    std::sort(m_extensionDescriptions.begin(), m_extensionDescriptions.end(), extensionCmp);

    m_extensionsMap.clear();
    m_extensionsArr.clear();
    m_activationMap.clear();

    for (const IExtensionDescription &description : m_extensionDescriptions)
    {
        if (m_extensionsMap.has(description.identifier))
        {
            // 基准同位置 console.error：重复 identifier 只留第一条，不覆盖。
            qWarning().noquote() << "[ExtensionDescriptionRegistry] extension already registered:"
                                 << description.identifier;
            continue;
        }

        m_extensionsMap.set(description.identifier, description);
        m_extensionsArr.append(description);

        const QStringList activationEvents = m_activationEventsReader.readActivationEvents(description);
        for (const QString &activationEvent : activationEvents)
            m_activationMap[activationEvent].append(description);
    }
}

int ExtensionDescriptionRegistry::set(QList<IExtensionDescription> extensionDescriptions)
{
    m_extensionDescriptions = std::move(extensionDescriptions);
    initialize();
    ++m_versionId;
    m_onDidChange.fire();
    return m_versionId;
}

DeltaExtensionsResult ExtensionDescriptionRegistry::deltaExtensions(const QList<IExtensionDescription> &toAdd,
                                                                    const QStringList &toRemove)
{
    // 同一 identifier 可能先被移除再以不同版本加回，故先处理移除（基准 :106）。
    m_extensionDescriptions = removeExtensions(m_extensionDescriptions, toRemove);
    m_extensionDescriptions.append(toAdd);

    // 加完立即剔除依赖成环的扩展，避免它们留在表里（基准 :114）。
    const QList<IExtensionDescription> looping = findLoopingExtensions(m_extensionDescriptions);
    QStringList loopingIds;
    loopingIds.reserve(looping.size());
    for (const IExtensionDescription &description : looping)
        loopingIds.append(description.identifier);
    m_extensionDescriptions = removeExtensions(m_extensionDescriptions, loopingIds);

    initialize();
    ++m_versionId;
    m_onDidChange.fire();
    return DeltaExtensionsResult(m_versionId, looping);
}

// extensionDescriptionRegistry.ts:118 `_findLoopingExtensions`。
QList<IExtensionDescription>
ExtensionDescriptionRegistry::findLoopingExtensions(const QList<IExtensionDescription> &extensionDescriptions)
{
    QHash<QString, QStringList> arcs;
    QSet<QString> nodesSet;
    QStringList nodesArr;

    const auto addNode = [&nodesSet, &nodesArr](const QString &id) {
        if (!nodesSet.contains(id))
        {
            nodesSet.insert(id);
            nodesArr.append(id);
        }
    };
    const auto addArc = [&](const QString &from, const QString &to) {
        addNode(from);
        addNode(to);
        arcs[from].append(to);
    };
    const auto getArcs = [&arcs](const QString &id) { return arcs.value(id); };

    ExtensionIdentifierMap<IExtensionDescription> descriptions;
    for (const IExtensionDescription &description : extensionDescriptions)
    {
        descriptions.set(description.identifier, description);
        for (const QString &dependencyId : description.dependencies)
            addArc(ExtensionIdentifier::toKey(description.identifier), ExtensionIdentifier::toKey(dependencyId));
    }

    // 无依赖的节点是初始的可用集（基准 :182）。
    QSet<QString> good;
    QStringList nodes;
    for (const QString &id : nodesArr)
    {
        if (getArcs(id).isEmpty())
            good.insert(id);
        else
            nodes.append(id);
    }

    bool madeProgress = false;
    do
    {
        madeProgress = false;
        for (int i = 0; i < nodes.size(); ++i)
        {
            const QString id = nodes.at(i);
            bool onlyGoodArcs = true;
            for (const QString &dependency : getArcs(id))
                if (!good.contains(dependency))
                {
                    onlyGoodArcs = false;
                    break;
                }
            if (onlyGoodArcs)
            {
                nodes.removeAt(i);
                --i;
                good.insert(id);
                madeProgress = true;
            }
        }
    } while (madeProgress);

    // 剩下的节点都在环上（基准 :208）。
    QList<IExtensionDescription> looping;
    looping.reserve(nodes.size());
    for (const QString &id : nodes)
        if (std::optional<IExtensionDescription> description = descriptions.get(id))
            looping.append(*description);
    return looping;
}

bool ExtensionDescriptionRegistry::containsActivationEvent(const QString &activationEvent) const
{
    return m_activationMap.contains(activationEvent);
}

bool ExtensionDescriptionRegistry::containsExtension(const QString &extensionId) const
{
    return m_extensionsMap.has(extensionId);
}

QList<IExtensionDescription>
ExtensionDescriptionRegistry::getExtensionDescriptionsForActivationEvent(const QString &activationEvent) const
{
    return m_activationMap.value(activationEvent);
}

QList<IExtensionDescription> ExtensionDescriptionRegistry::getAllExtensionDescriptions() const
{
    return m_extensionsArr;
}

ExtensionDescriptionRegistrySnapshot ExtensionDescriptionRegistry::getSnapshot() const
{
    return ExtensionDescriptionRegistrySnapshot(m_versionId, getAllExtensionDescriptions());
}

std::optional<IExtensionDescription>
ExtensionDescriptionRegistry::getExtensionDescription(const QString &extensionId) const
{
    return m_extensionsMap.get(extensionId);
}

std::optional<IExtensionDescription>
ExtensionDescriptionRegistry::getExtensionDescriptionByUUID(const QString &uuid) const
{
    for (const IExtensionDescription &description : m_extensionsArr)
        if (description.uuid && *description.uuid == uuid)
            return description;
    return std::nullopt;
}

std::optional<IExtensionDescription>
ExtensionDescriptionRegistry::getExtensionDescriptionByIdOrUUID(const QString &extensionId,
                                                                const std::optional<QString> &uuid) const
{
    if (std::optional<IExtensionDescription> byId = getExtensionDescription(extensionId))
        return byId;
    if (uuid)
        return getExtensionDescriptionByUUID(*uuid);
    return std::nullopt;
}

} // namespace nextpilot::plotscope::workbench
