#include "platform/configuration/common/configurationRegistry.h"

// === ConfigurationScope 7 值 1:1（对位基准 configurationRegistry.ts:193/1235）===
namespace nextpilot::plotscope::configuration {

ConfigurationScope parseScope(const QString &scope)
{
    // 对位基准 parseScope 的 switch + default→WINDOW。用 compare 不区分大小写以兼容
    // contributes 里出现的 "APPLICATION"/"machine-overridable" 等大小写变体。
    const QString s = scope.trimmed();
    if (s.compare(QStringLiteral("application"), Qt::CaseInsensitive) == 0)
        return ConfigurationScope::Application;
    if (s.compare(QStringLiteral("machine"), Qt::CaseInsensitive) == 0)
        return ConfigurationScope::Machine;
    if (s.compare(QStringLiteral("application-machine"), Qt::CaseInsensitive) == 0)
        return ConfigurationScope::ApplicationMachine;
    if (s.compare(QStringLiteral("resource"), Qt::CaseInsensitive) == 0)
        return ConfigurationScope::Resource;
    if (s.compare(QStringLiteral("machine-overridable"), Qt::CaseInsensitive) == 0)
        return ConfigurationScope::MachineOverridable;
    if (s.compare(QStringLiteral("language-overridable"), Qt::CaseInsensitive) == 0)
        return ConfigurationScope::LanguageOverridable;
    return ConfigurationScope::Window; // 含 "window" 与所有未知值（基准 default 分支）。
}

QString configurationScopeToString(ConfigurationScope scope)
{
    switch (scope)
    {
        case ConfigurationScope::Application: return QStringLiteral("application");
        case ConfigurationScope::Machine: return QStringLiteral("machine");
        case ConfigurationScope::ApplicationMachine: return QStringLiteral("application-machine");
        case ConfigurationScope::Window: return QStringLiteral("window");
        case ConfigurationScope::Resource: return QStringLiteral("resource");
        case ConfigurationScope::LanguageOverridable: return QStringLiteral("language-overridable");
        case ConfigurationScope::MachineOverridable: return QStringLiteral("machine-overridable");
    }
    return QStringLiteral("window");
}

ConfigurationStorageLayer storageLayerFor(ConfigurationScope scope)
{
    switch (scope)
    {
        case ConfigurationScope::Application:
        case ConfigurationScope::Machine:
        case ConfigurationScope::ApplicationMachine: return ConfigurationStorageLayer::App;
        case ConfigurationScope::Window: return ConfigurationStorageLayer::Workspace;
        case ConfigurationScope::Resource:
        case ConfigurationScope::LanguageOverridable: return ConfigurationStorageLayer::Document;
        case ConfigurationScope::MachineOverridable:
            // 机器级但可被 workspace/folder 覆盖：本仓无 remote 层，收敛到 workspace 承载。
            return ConfigurationStorageLayer::Workspace;
    }
    return ConfigurationStorageLayer::App;
}

} // namespace nextpilot::plotscope::configuration

namespace nextpilot::plotscope::workbench {

ConfigurationRegistry &ConfigurationRegistry::instance()
{
    static ConfigurationRegistry self;
    return self;
}

IConfigurationNode ConfigurationRegistry::registerConfiguration(const IConfigurationNode &configuration, bool validate)
{
    (void)validate; // 字段白名单校验在 contributes 解析层完成（对位基准 validate 参数语义）。
    m_nodes.push_back(configuration);
    fireSchemaChanged();
    return configuration;
}

void ConfigurationRegistry::registerConfigurations(const QList<IConfigurationNode> &configurations, bool validate)
{
    (void)validate; // 字段白名单校验在 contributes 解析层完成（对位基准 validate 参数语义）。
    for (const IConfigurationNode &node : configurations)
        m_nodes.push_back(node);
    if (!configurations.isEmpty())
        fireSchemaChanged();
}

void ConfigurationRegistry::deregisterConfigurations(const QList<IConfigurationNode> &configurations)
{
    for (const IConfigurationNode &node : configurations)
    {
        for (int i = m_nodes.size() - 1; i >= 0; --i)
            if (m_nodes[i].id == node.id)
                m_nodes.removeAt(i);
    }
    if (!configurations.isEmpty())
        fireSchemaChanged();
}

void ConfigurationRegistry::registerOverrideIdentifiers(const QStringList &identifiers)
{
    for (const QString &id : identifiers)
        if (!m_overrideIdentifiers.contains(id))
            m_overrideIdentifiers.push_back(id);
}

QList<IConfigurationNode> ConfigurationRegistry::getConfigurations() const { return m_nodes; }

QHash<QString, IRegisteredConfigurationPropertySchema> ConfigurationRegistry::getConfigurationProperties() const
{
    QHash<QString, IRegisteredConfigurationPropertySchema> result;
    int order = 0;
    for (const IConfigurationNode &node : m_nodes)
    {
        for (const IConfigurationPropertySchema &prop : node.properties)
        {
            IRegisteredConfigurationPropertySchema registered;
            static_cast<IConfigurationPropertySchema &>(registered) = prop;
            registered.orderRegistered = order++;
            result.insert(prop.key, registered);
        }
    }
    return result;
}

QStringList ConfigurationRegistry::getOverrideIdentifiers() const { return m_overrideIdentifiers; }

std::unique_ptr<base::IDisposable> ConfigurationRegistry::onDidSchemaChange(SchemaChangeCallback callback)
{
    const quint64 id = m_nextCallbackId++;
    m_schemaChangeCallbacks.emplace_back(id, std::move(callback));
    return base::toDisposable([this, id]() {
        for (auto it = m_schemaChangeCallbacks.begin(); it != m_schemaChangeCallbacks.end(); ++it)
            if (it->first == id)
            {
                m_schemaChangeCallbacks.erase(it);
                break;
            }
    });
}

void ConfigurationRegistry::fireSchemaChanged()
{
    // 快照遍历：回调内 dispose 订阅不会使当前迭代失效。
    auto snapshot = m_schemaChangeCallbacks;
    for (const auto &entry : snapshot)
        if (entry.second)
            entry.second();
}

} // namespace nextpilot::plotscope::workbench
