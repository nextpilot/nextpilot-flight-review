#include "extensionsRegistry.h"

#include <stdexcept>

namespace nextpilot::plotscope::workbench {

ExtensionMessageCollector::ExtensionMessageCollector(std::function<void(const IMessage &)> messageHandler,
                                                     const IExtensionDescription &extension,
                                                     const QString &extensionPointId)
    : m_messageHandler(std::move(messageHandler)), m_extension(extension), m_extensionPointId(extensionPointId)
{
}

void ExtensionMessageCollector::msg(foundation::Severity type, const QString &message)
{
    if (!m_messageHandler)
        return;
    m_messageHandler(IMessage{type, message, m_extension.identifier, m_extensionPointId});
}

ExtensionIdentifierSet ExtensionPointUserDelta::toSet(const QList<IExtensionPointUser> &users)
{
    ExtensionIdentifierSet result;
    for (const IExtensionPointUser &user : users)
        result.add(user.description.identifier);
    return result;
}

ExtensionPointUserDelta ExtensionPointUserDelta::compute(const QList<IExtensionPointUser> *previous,
                                                         const QList<IExtensionPointUser> &current)
{
    // 基准 :87 `if (!previous || !previous.length) return new ExtensionPointUserDelta(current, [])`
    if (!previous || previous->isEmpty())
        return ExtensionPointUserDelta(current, {});
    // 基准 :90 `if (!current || !current.length) return new ExtensionPointUserDelta([], previous)`
    if (current.isEmpty())
        return ExtensionPointUserDelta({}, *previous);

    const ExtensionIdentifierSet previousSet = toSet(*previous);
    const ExtensionIdentifierSet currentSet = toSet(current);

    QList<IExtensionPointUser> added;
    for (const IExtensionPointUser &user : current)
    {
        if (!previousSet.has(user.description.identifier))
            added.append(user);
    }
    QList<IExtensionPointUser> removed;
    for (const IExtensionPointUser &user : *previous)
    {
        if (!currentSet.has(user.description.identifier))
            removed.append(user);
    }
    return ExtensionPointUserDelta(std::move(added), std::move(removed));
}

std::unique_ptr<base::IDisposable> ExtensionPoint::setHandler(IExtensionPointHandler handler)
{
    // 基准 :129 `if (this._handler !== null) { throw new Error('Handler already set!'); }`
    if (m_handler)
        throw std::runtime_error("Handler already set!");
    m_handler = std::move(handler);
    handle();
    // 基准 :135 返回 `{ dispose: () => { this._handler = null; } }`
    return base::toDisposable([this] { m_handler.reset(); });
}

void ExtensionPoint::acceptUsers(const QList<IExtensionPointUser> &users)
{
    m_delta = ExtensionPointUserDelta::compute(m_users ? &*m_users : nullptr, users);
    m_users = users;
    handle();
}

void ExtensionPoint::handle()
{
    // 基准 :148 `if (this._handler === null || this._users === null || this._delta === null) return;`
    if (!m_handler || !m_users || !m_delta)
        return;
    (*m_handler)(*m_users, *m_delta);
}

ExtensionPoint *ExtensionsRegistryImpl::registerExtensionPoint(const IExtensionPointDescriptor &desc)
{
    for (const std::unique_ptr<ExtensionPoint> &point : m_extensionPoints)
    {
        // 基准 :681 `if (this._extensionPoints.has(desc.extensionPoint)) throw ...`
        if (point->name() == desc.extensionPoint)
        {
            throw std::runtime_error(
                QStringLiteral("Duplicate extension point: %1").arg(desc.extensionPoint).toStdString());
        }
    }
    m_extensionPoints.push_back(std::make_unique<ExtensionPoint>(desc.extensionPoint));
    return m_extensionPoints.back().get();
}

QList<ExtensionPoint *> ExtensionsRegistryImpl::getExtensionPoints() const
{
    // 基准 :697 `Array.from(this._extensionPoints.values())`：Map 值序即登记序。
    QList<ExtensionPoint *> result;
    result.reserve(static_cast<qsizetype>(m_extensionPoints.size()));
    for (const std::unique_ptr<ExtensionPoint> &point : m_extensionPoints)
        result.append(point.get());
    return result;
}

namespace {

// 函数内 static：首次取用才构造，避免跨 TU 静态初始化顺序问题。
// noexcept：ExtensionsRegistryImpl 是 noexcept 默认构造，静态期绑定不会抛。
ExtensionsRegistryImpl &extensionsRegistryInstance() noexcept
{
    static ExtensionsRegistryImpl registry;
    return registry;
}

} // namespace

ExtensionsRegistryImpl &ExtensionsRegistry = extensionsRegistryInstance();

} // namespace nextpilot::plotscope::workbench
