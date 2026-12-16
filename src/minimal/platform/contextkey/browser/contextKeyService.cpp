#include "contextKeyService.h"

namespace nextpilot::plotscope::commands {

void ContextKeyService::set(ContextKeyScope scope, const QString &key, const QVariant &value)
{
    if (key.isEmpty())
        return;
    QHash<QString, QVariant> &layer = m_layers[int(scope)];
    if (!value.isValid() || value.isNull())
        layer.remove(key);
    else
        layer.insert(key, value);
}

void ContextKeyService::reset(ContextKeyScope scope, const QString &key) { m_layers[int(scope)].remove(key); }

void ContextKeyService::clear(ContextKeyScope scope) { m_layers[int(scope)].clear(); }

void ContextKeyService::clearAll()
{
    for (auto &layer : m_layers)
        layer.clear();
}

ContextKeyService ContextKeyService::createOverlay(const QHash<QString, QVariant> &overlay) const
{
    ContextKeyService scoped;
    scoped.m_overlay = overlay;
    scoped.m_parent = this;
    return scoped;
}

QVariant ContextKeyService::getValue(const QString &key) const
{
    const auto oit = m_overlay.constFind(key);
    if (oit != m_overlay.constEnd())
        return oit.value();
    for (int i = 2; i >= 0; --i)
    {
        const auto it = m_layers[i].constFind(key);
        if (it != m_layers[i].constEnd())
            return it.value();
    }
    return m_parent ? m_parent->getValue(key) : QVariant();
}

bool ContextKeyService::contains(const QString &key) const
{
    if (m_overlay.contains(key))
        return true;
    for (const auto &layer : m_layers)
        if (layer.contains(key))
            return true;
    return m_parent && m_parent->contains(key);
}

QHash<QString, QVariant> ContextKeyService::merged() const
{
    QHash<QString, QVariant> out = m_parent ? m_parent->merged() : QHash<QString, QVariant>{};
    for (auto it = m_overlay.constBegin(); it != m_overlay.constEnd(); ++it)
        out.insert(it.key(), it.value());
    for (const auto &layer : m_layers) // Shell → Panel → View，内层覆盖外层
        for (auto it = layer.constBegin(); it != layer.constEnd(); ++it)
            out.insert(it.key(), it.value());
    return out;
}

ContextKeyExpr ContextKeyService::compileCached(const QString &source, QString *error) const
{
    const auto it = m_whenCache.constFind(source);
    if (it != m_whenCache.constEnd())
    {
        // 缓存命中也要回填诊断：非法 when 串首次编译后 diagnostics 只能拿一次，
        // 若第二次求值时调用方传了 error，必须拿到同一份错误文本。
        if (error)
            *error = it.value().error;
        return it.value().expr;
    }
    QString compileError;
    const ContextKeyExpr compiled = ContextKeyExpr::compile(source, &compileError);
    m_whenCache.insert(source, WhenEntry{compiled, compileError});
    ++m_parseCount;
    if (error)
        *error = compileError;
    return compiled;
}

ContextKeyExpr ContextKeyService::whenExpr(const QString &source, QString *error) const
{
    return compileCached(source, error);
}

bool ContextKeyService::contextMatchesRules(const QString &whenSource, QString *error) const
{
    if (whenSource.isEmpty())
        return true; // 基准：空 when 不设限。
    return whenExpr(whenSource, error).evaluate(*this);
}

ContextKeyService &contextKeyService()
{
    // 对位 VSCode `IContextKeyService`：进程级单例，when 求值职责归它，命令注册表不持有上下文。
    static ContextKeyService instance;
    return instance;
}

} // namespace nextpilot::plotscope::commands
