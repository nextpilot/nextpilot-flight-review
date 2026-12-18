#include "extensionsRegistry.h"

namespace nextpilot::plotscope::workbench {

// 单例由函数内 static 持有（`instance()`），故声明方的静态注册期调用是安全的：
// 首次调用才构造本表，不存在"静态初始化顺序"问题，也不需要第二份进程级静态存储。

ExtensionsRegistry &ExtensionsRegistry::instance()
{
    static ExtensionsRegistry registry;
    return registry;
}

bool ExtensionPoint::setHandler(std::function<void(const QList<ExtensionPointContribution> &)> handler)
{
    if (!handler)
        return false;
    if (m_handler)
        return false; // 对位基准 setHandler 的「Handler already set!」
    m_handler = std::move(handler);
    // 设置即结算一次全量：对位基准 setHandler 内部的 _handle() 调用。
    m_handler(ExtensionsRegistry::instance().contributions(m_name));
    return true;
}

void ExtensionPoint::clearHandler() { m_handler = nullptr; }

ExtensionPoint *ExtensionsRegistry::registerExtensionPoint(const QString &extensionPoint)
{
    if (extensionPoint.isEmpty())
        return nullptr;
    auto existing = m_points.find(extensionPoint);
    if (existing != m_points.end())
        return &existing.value();

    m_points.insert(extensionPoint, ExtensionPoint(extensionPoint));
    m_byPoint.insert(extensionPoint, {});
    m_order.append(extensionPoint);
    // QHash 节点不随插入别 key 搬迁，句柄在该点被移除前稳定。
    return &m_points.find(extensionPoint).value();
}

bool ExtensionsRegistry::isExtensionPoint(const QString &extensionPoint) const
{
    return m_byPoint.contains(extensionPoint);
}

QStringList ExtensionsRegistry::extensionPoints() const { return m_order; }

void ExtensionsRegistry::collect(const QString &extensionPoint, const QString &owner, const QJsonObject &value)
{
    if (extensionPoint.isEmpty())
        return;
    // 未登记的扩展点不收集：机制层只收"已声明"的键；未声明的键由调用方按未知键处理
    // （对位基准：registerExtensionPoint 之外写 contributes 会被 schema 校验判为未知键）。
    if (!m_byPoint.contains(extensionPoint))
        return;
    m_byPoint[extensionPoint].append(ExtensionPointContribution{owner, value});
    fire(extensionPoint);
}

void ExtensionsRegistry::uncollect(const QString &owner)
{
    if (owner.isEmpty())
        return;
    for (auto it = m_byPoint.begin(); it != m_byPoint.end(); ++it)
    {
        QList<ExtensionPointContribution> &list = it.value();
        const int before = list.size();
        for (int i = list.size() - 1; i >= 0; --i)
        {
            if (list.at(i).owner == owner)
                list.removeAt(i);
        }
        if (list.size() != before)
            fire(it.key());
    }
}

void ExtensionsRegistry::clear()
{
    m_byPoint.clear();
    m_points.clear();
    m_order.clear();
}

QList<ExtensionPointContribution> ExtensionsRegistry::contributions(const QString &extensionPoint) const
{
    return m_byPoint.value(extensionPoint);
}

QStringList ExtensionsRegistry::owners(const QString &extensionPoint) const
{
    QStringList out;
    for (const ExtensionPointContribution &contribution : m_byPoint.value(extensionPoint))
    {
        if (!out.contains(contribution.owner))
            out << contribution.owner;
    }
    return out;
}

int ExtensionsRegistry::onDidChange(const std::function<void(const QString &)> &listener)
{
    if (!listener)
        return 0;
    const int token = m_nextToken++;
    m_listeners.insert(token, listener);
    return token;
}

void ExtensionsRegistry::offDidChange(int token) { m_listeners.remove(token); }

void ExtensionsRegistry::fire(const QString &extensionPoint)
{
    // 复制一份再回调：监听者可能在回调里注销自己。
    const auto listeners = m_listeners;
    for (const auto &listener : listeners)
        listener(extensionPoint);

    // 扩展点句柄的 handler：推全量（基准 setHandler 的 handler 形状同此）。
    const auto point = m_points.constFind(extensionPoint);
    if (point != m_points.constEnd())
    {
        const auto handler = point.value().m_handler; // 拷贝：handler 内可能 clearHandler
        if (handler)
            handler(contributions(extensionPoint));
    }
}

} // namespace nextpilot::plotscope::workbench
