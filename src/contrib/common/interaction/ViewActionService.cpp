#include "ViewActionService.h"

namespace nextpilot::plotscope::context {

void ViewActionService::registerViewAction(const QString &id, ViewActionHandler handler)
{
    if (handler)
    {
        m_viewActions.insert(id, std::move(handler));
        Q_EMIT objectAdded(id); // M2.8：统一节点信号（带 key）
    }
}

bool ViewActionService::unregisterViewAction(const QString &id)
{
    if (!m_viewActions.remove(id))
        return false;
    Q_EMIT objectRemoved(id);
    return true;
}

int ViewActionService::unregisterViewActionsWithPrefix(const QString &prefix)
{
    int removed = 0;
    for (auto it = m_viewActions.begin(); it != m_viewActions.end();)
    {
        if (!it.key().startsWith(prefix))
        {
            ++it;
            continue;
        }
        const QString key = it.key();
        it = m_viewActions.erase(it);
        Q_EMIT objectRemoved(key);
        ++removed;
    }
    return removed;
}

bool ViewActionService::dispatchViewAction(const QString &id, const QVariantMap &params, Result<QVariant> &out) const
{
    const auto it = m_viewActions.constFind(id);
    if (it == m_viewActions.constEnd())
        return false;
    // 先拷贝再调用：handler 执行期间可能注册新 action（面板构造期就 insert），
    // 重散列会把被引用的函数对象搬走并释放，引用调用会踩空。
    const ViewActionHandler handler = it.value();
    out = handler(params);
    return true;
}

void ViewActionService::registerPropertyProvider(SelectionKind kind, PropertyProvider provider)
{
    if (provider)
        m_propertyProviders.insert(static_cast<int>(kind), std::move(provider));
}

bool ViewActionService::unregisterPropertyProvider(SelectionKind kind)
{
    return m_propertyProviders.remove(static_cast<int>(kind));
}

bool ViewActionService::queryPropertySchema(const Selection &selection, QJsonObject &out) const
{
    const auto it = m_propertyProviders.constFind(static_cast<int>(selection.kind));
    if (it == m_propertyProviders.constEnd())
        return false;
    // 拷贝后调用：provider 执行期间被替换/移除时，本地副本仍然有效。
    const PropertyProvider provider = it.value();
    out = provider(selection);
    return true;
}

void ViewActionService::registerPropertySetter(SelectionKind kind, PropertySetter setter)
{
    if (setter)
        m_propertySetters.insert(static_cast<int>(kind), std::move(setter));
}

bool ViewActionService::unregisterPropertySetter(SelectionKind kind)
{
    return m_propertySetters.remove(static_cast<int>(kind));
}

bool ViewActionService::applyProperty(const Selection &selection, const QString &objectId, const QString &key,
                                      const QString &value, QString *err) const
{
    const auto it = m_propertySetters.constFind(static_cast<int>(selection.kind));
    if (it == m_propertySetters.constEnd())
    {
        if (err)
            *err = QStringLiteral("该对象类型没有属性写入器");
        return false;
    }
    // 拷贝后调用：setter 执行期间被替换/移除时，本地副本仍然有效。
    const PropertySetter setter = it.value();
    return setter(selection, objectId, key, value, err);
}

void ViewActionService::registerTransformEvaluator(TransformEvalFn fn) { m_transformEvaluator = std::move(fn); }

bool ViewActionService::unregisterTransformEvaluator()
{
    if (!m_transformEvaluator)
        return false;
    m_transformEvaluator = nullptr;
    return true;
}

bool ViewActionService::evalTransform(const QJsonObject &request, uint32_t cap, const QVector<double> &t,
                                      const QVector<double> &v, Result<QVector<double>> &out) const
{
    // 拷贝后调用：求值期间被重新注册时，本地副本仍然有效。
    const TransformEvalFn fn = m_transformEvaluator;
    if (!fn)
        return false;
    out = fn(request, cap, t, v);
    return true;
}

void ViewActionService::registerFilterOps(FilterOps ops) { m_filterOps = std::move(ops); }

void ViewActionService::registerMarkerOps(MarkerOps ops) { m_markerOps = std::move(ops); }

void ViewActionService::registerTransformScriptOps(TransformScriptOps ops) { m_transformScriptOps = std::move(ops); }

void ViewActionService::registerOpCatalogue(OpCatalogueFn fn) { m_opCatalogue = std::move(fn); }

QStringList ViewActionService::opCatalogue() const { return m_opCatalogue ? m_opCatalogue() : QStringList(); }

} // namespace nextpilot::plotscope::context
