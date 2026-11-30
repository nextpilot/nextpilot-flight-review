#include "MinimalConfigurationService.h"

namespace nextpilot::plotscope::workbench::settings {

namespace {
using nextpilot::plotscope::configuration::ConfigurationScope;
using nextpilot::plotscope::workbench::ConfigurationInspect;
using nextpilot::plotscope::workbench::ConfigurationProperty;
using nextpilot::plotscope::workbench::ConfigurationSpec;

ConfigurationSpec builtinSpec()
{
    ConfigurationSpec spec;
    spec.id = QStringLiteral("core.settings");
    spec.title = QStringLiteral("通用");
    spec.order = 0;

    ConfigurationProperty theme;
    theme.key = QStringLiteral("app/theme");
    theme.type = QStringLiteral("string");
    theme.defaultValue = QStringLiteral("light");
    theme.enumValues = {QStringLiteral("light"), QStringLiteral("dark")};
    theme.description = QStringLiteral("界面主题");
    spec.properties.append(theme);

    ConfigurationProperty recovery;
    recovery.key = QStringLiteral("app/startup.recovery");
    recovery.type = QStringLiteral("string");
    recovery.defaultValue = QStringLiteral("layout");
    recovery.enumValues = {QStringLiteral("off"), QStringLiteral("layout"), QStringLiteral("full")};
    recovery.description = QStringLiteral("启动恢复档位");
    spec.properties.append(recovery);

    return spec;
}
} // namespace

MinimalConfigurationService::MinimalConfigurationService(
    nextpilot::plotscope::configuration::ConfigurationService &settings)
    : m_settings(settings), m_specs{builtinSpec()}
{
}

QList<ConfigurationSpec> MinimalConfigurationService::configurations() const { return m_specs; }

void MinimalConfigurationService::setUserValue(const QString &key, const QJsonValue &value)
{
    if (key.isEmpty())
        return;
    if (value.isUndefined())
        m_settings.remove(key);
    else
        m_settings.setValue(key, value.toVariant());
}

void MinimalConfigurationService::setWorkspaceValue(const QString &key, const QJsonValue &value)
{
    // minimal 的声明键已经是完整存储键；工作区层写入仍按完整键落，避免再造第二套命名空间。
    setUserValue(key, value);
}

void MinimalConfigurationService::setDocumentValue(const QString &key, const QJsonValue &value)
{
    setUserValue(key, value);
}

QJsonValue MinimalConfigurationService::effectiveValue(const QString &key) const
{
    for (const auto &cfg : configurations())
        for (const auto &prop : cfg.properties)
            if (prop.key == key)
                return m_settings.contains(key) ? m_settings.value(key).toJsonValue() : prop.defaultValue;
    return m_settings.contains(key) ? m_settings.value(key).toJsonValue() : QJsonValue(QJsonValue::Undefined);
}

ConfigurationInspect MinimalConfigurationService::inspect(const QString &key) const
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

    const bool set = m_settings.contains(key);
    if (set)
    {
        ins.user.value = m_settings.value(key).toJsonValue();
        ins.user.set = true;
    }
    ins.effective = effectiveValue(key);
    return ins;
}

void MinimalConfigurationService::reset(const QString &key)
{
    if (key.isEmpty())
        return;
    m_settings.remove(key);
}

QList<nextpilot::plotscope::workbench::IConfigurationService::Diagnostic>
MinimalConfigurationService::diagnostics() const
{
    return {};
}

} // namespace nextpilot::plotscope::workbench::settings
