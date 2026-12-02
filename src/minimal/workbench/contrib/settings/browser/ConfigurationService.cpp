#include "ConfigurationService.h"

namespace nextpilot::plotscope::workbench::settings {

namespace {
using nextpilot::plotscope::configuration::ConfigurationScope;
using nextpilot::plotscope::workbench::ConfigurationInspect;
using nextpilot::plotscope::workbench::ConfigurationNode;
using nextpilot::plotscope::workbench::ConfigurationPropertySchema;

ConfigurationNode builtinSpec()
{
    ConfigurationNode spec;
    spec.id = QStringLiteral("core.settings");
    spec.title = QStringLiteral("通用");
    spec.order = 0;

    ConfigurationPropertySchema theme;
    theme.key = QStringLiteral("app/theme");
    theme.type = QStringLiteral("string");
    theme.defaultValue = QStringLiteral("light");
    theme.enumValues = {QStringLiteral("light"), QStringLiteral("dark")};
    theme.description = QStringLiteral("界面主题");
    theme.scope = QStringLiteral("application");
    spec.properties.append(theme);

    ConfigurationPropertySchema recovery;
    recovery.key = QStringLiteral("app/startup.recovery");
    recovery.type = QStringLiteral("string");
    recovery.defaultValue = QStringLiteral("layout");
    recovery.enumValues = {QStringLiteral("off"), QStringLiteral("layout"), QStringLiteral("full")};
    recovery.description = QStringLiteral("启动恢复档位");
    recovery.scope = QStringLiteral("application");
    spec.properties.append(recovery);

    return spec;
}
} // namespace

ConfigurationService::ConfigurationService(nextpilot::plotscope::configuration::ConfigurationService &settings)
    : m_settings(settings), m_specs{builtinSpec()}
{
}

QList<ConfigurationNode> ConfigurationService::configurations() const
{
    QList<ConfigurationNode> all = m_specs;
    for (const auto &specs : m_extensionSpecs)
        all.append(specs);
    return all;
}

void ConfigurationService::declare(const QString &owner,
                                   const QList<nextpilot::plotscope::workbench::ConfigurationNode> &specs)
{
    if (owner.isEmpty() || specs.isEmpty())
        return;
    m_extensionSpecs.insert(owner, specs);
}

void ConfigurationService::undeclare(const QString &owner) { m_extensionSpecs.remove(owner); }

void ConfigurationService::setUserValue(const QString &key, const QJsonValue &value)
{
    if (key.isEmpty())
        return;
    if (value.isUndefined())
        m_settings.remove(key);
    else
        m_settings.setValue(key, value.toVariant());
}

void ConfigurationService::setWorkspaceValue(const QString &key, const QJsonValue &value)
{
    if (key.isEmpty())
        return;
    if (value.isUndefined())
        m_settings.removeScoped(ConfigurationScope::Workspace, key);
    else
        m_settings.setScopedValue(ConfigurationScope::Workspace, key, value.toVariant());
}

void ConfigurationService::setDocumentValue(const QString &key, const QJsonValue &value)
{
    if (key.isEmpty())
        return;
    if (value.isUndefined())
        m_settings.removeScoped(ConfigurationScope::Resource, key);
    else
        m_settings.setScopedValue(ConfigurationScope::Resource, key, value.toVariant());
}

namespace {
bool layerSet(const nextpilot::plotscope::configuration::ConfigurationService &settings,
              nextpilot::plotscope::configuration::ConfigurationScope scope, const QString &key)
{
    return settings.contains(settings.scopedKey(scope, key));
}
QJsonValue layerValue(const nextpilot::plotscope::configuration::ConfigurationService &settings,
                      nextpilot::plotscope::configuration::ConfigurationScope scope, const QString &key)
{
    return settings.scopedValue(scope, key).toJsonValue();
}
} // namespace

QJsonValue ConfigurationService::effectiveValue(const QString &key) const
{
    bool declared = false;
    QString scope = QStringLiteral("application");
    QJsonValue defaultValue;
    for (const auto &cfg : configurations())
        for (const auto &prop : cfg.properties)
            if (prop.key == key)
            {
                declared = true;
                scope = prop.scope.isEmpty() ? QStringLiteral("application") : prop.scope;
                defaultValue = prop.defaultValue;
            }

    if (!declared)
        return m_settings.contains(key) ? m_settings.value(key).toJsonValue() : QJsonValue(QJsonValue::Undefined);

    // application 作用域只有 user/默认值；其余作用域才参与 document ← workspace ← user 合并。
    if (scope != QStringLiteral("application"))
    {
        if (layerSet(m_settings, ConfigurationScope::Resource, key))
            return layerValue(m_settings, ConfigurationScope::Resource, key);
        if (layerSet(m_settings, ConfigurationScope::Workspace, key))
            return layerValue(m_settings, ConfigurationScope::Workspace, key);
    }
    if (m_settings.contains(key))
        return m_settings.value(key).toJsonValue();
    return defaultValue;
}

ConfigurationInspect ConfigurationService::inspect(const QString &key) const
{
    ConfigurationInspect ins;
    ins.key = key;
    ins.scope = QStringLiteral("application");
    for (const auto &cfg : configurations())
        for (const auto &prop : cfg.properties)
            if (prop.key == key)
            {
                ins.declared = true;
                ins.declaredOwner = QStringLiteral("core.settings");
                ins.defaultValue = prop.defaultValue;
                ins.scope = prop.scope.isEmpty() ? QStringLiteral("application") : prop.scope;
            }

    if (m_settings.contains(key))
    {
        ins.user.value = m_settings.value(key).toJsonValue();
        ins.user.set = true;
    }
    if (layerSet(m_settings, ConfigurationScope::Workspace, key))
    {
        ins.workspace.value = layerValue(m_settings, ConfigurationScope::Workspace, key);
        ins.workspace.set = true;
    }
    if (layerSet(m_settings, ConfigurationScope::Resource, key))
    {
        ins.document.value = layerValue(m_settings, ConfigurationScope::Resource, key);
        ins.document.set = true;
    }
    ins.effective = effectiveValue(key);
    return ins;
}

void ConfigurationService::reset(const QString &key)
{
    if (key.isEmpty())
        return;
    m_settings.remove(key);
    m_settings.removeScoped(ConfigurationScope::Workspace, key);
    m_settings.removeScoped(ConfigurationScope::Resource, key);
}

QList<nextpilot::plotscope::workbench::IConfigurationService::Diagnostic> ConfigurationService::diagnostics() const
{
    return {};
}

} // namespace nextpilot::plotscope::workbench::settings
