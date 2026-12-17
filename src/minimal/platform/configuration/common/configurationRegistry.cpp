#include "platform/configuration/common/configurationRegistry.h"
#include "platform/configuration/common/configuration.h" // getLanguageTagSettingPlainKey（workbench 侧自由函数）

#include <QDebug>
#include <QJsonArray>
#include <QRegularExpression>
#include <QSet>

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

ConfigurationRegistry::ConfigurationRegistry()
{
    // 对位基准构造函数尾部的 this.registerOverridePropertyPatternKey()：
    // 7 个分桶常量的 patternProperties 从此有 [id] 覆盖键条目。
    registerOverridePropertyPatternKey();
}

ConfigurationRegistry &ConfigurationRegistry::instance()
{
    static ConfigurationRegistry self;
    return self;
}

// 对位基准 configurationRegistry.ts:863-920 validateAndRegisterProperties 的登记侧：
// 继承 scope/restrictedProperties、按 validateProperty 过滤非法属性、experiment 与 onExP 标签互校。
IConfigurationNode ConfigurationRegistry::filterConfiguration(const IConfigurationNode &configuration, bool validate,
                                                              const std::optional<IExtensionInfo> &extensionInfo,
                                                              const QStringList &restrictedProperties,
                                                              const QString &scope)
{
    IConfigurationNode filtered = configuration;
    const QString effectiveScope = configuration.scope.isEmpty() ? scope : configuration.scope; // :864
    const std::optional<IExtensionInfo> effectiveExtension =
        configuration.extensionInfo ? configuration.extensionInfo : extensionInfo;

    QList<IConfigurationPropertySchema> kept;
    kept.reserve(configuration.properties.size());
    for (IConfigurationPropertySchema property : configuration.properties)
    {
        // :886-892 update scope：[identifier] 覆盖键没有 scope（基准置 undefined）；
        // 其余属性未声明 scope 时继承节点/上级 scope；restricted 名单继承同样只在
        // 非覆盖键分支生效（基准 :891 在 else 内）。
        if (OVERRIDE_PROPERTY_REGEX.match(property.key).hasMatch())
        {
            property.scope = std::nullopt; // No scope for overridable properties `[${identifier}]`
        }
        else
        {
            if (!property.scope.has_value())
                property.scope = configuration::parseScope(effectiveScope);
            if (!property.restricted)
                property.restricted = restrictedProperties.contains(property.key);
        }

        // :894-902 experiment 与 'onExP' 标签必须成对：有 experiment 补标签，只有标签则补 startup 实验。
        bool hasOnExpTag = false;
        for (const QString &tag : property.tags)
            if (tag.compare(QStringLiteral("onexp"), Qt::CaseInsensitive) == 0)
            {
                hasOnExpTag = true;
                break;
            }
        if (property.experiment.has_value())
        {
            if (!hasOnExpTag)
                property.tags.push_back(QStringLiteral("onExP"));
        }
        else if (hasOnExpTag)
        {
            qWarning() << "Invalid tag 'onExP' found for property" << property.key
                       << "- please use the 'experiment' property instead.";
            property.experiment = std::make_tuple(QStringLiteral("startup"), std::optional<QString>(), false); // :901
        }

        // :875-878 校验失败的属性直接丢弃（不再注册）。
        if (validate)
        {
            IRegisteredConfigurationPropertySchema registered;
            static_cast<IConfigurationPropertySchema &>(registered) = property;
            const std::optional<QString> error =
                validateProperty(property.key, registered,
                                 effectiveExtension ? std::optional<QString>(effectiveExtension->id) : std::nullopt);
            if (error.has_value())
            {
                qWarning() << "Configuration property not registered:" << *error;
                continue;
            }
        }

        // :913-915 未给 deprecationMessage 且给了 markdown 版时回填纯文本版
        //（基准只对 included 属性做）。
        if (property.included && property.deprecationMessage.isEmpty() &&
            !property.markdownDeprecationMessage.isEmpty())
            property.deprecationMessage = property.markdownDeprecationMessage;

        kept.push_back(property);
    }
    filtered.properties = kept;
    filtered.scope = effectiveScope;
    if (!effectiveExtension)
        filtered.extensionInfo.reset();
    else
        filtered.extensionInfo = effectiveExtension;

    // :1017-1019 allOf 子分组递归登记，继承 scope / restrictedProperties。
    for (IConfigurationNode &sub : filtered.allOf)
        sub = filterConfiguration(sub, validate, effectiveExtension, restrictedProperties, effectiveScope);
    return filtered;
}

namespace {

// 由一条 default configuration 覆盖项回填 key → (value, source)，后登记者覆盖先登记者（基准同序）。
void applyDefaultsEntry(QHash<QString, IConfigurationDefaultOverrideValue> &target,
                        const IConfigurationDefaults &defaults, QSet<QString> &bucket)
{
    for (auto it = defaults.overrides.constBegin(); it != defaults.overrides.constEnd(); ++it)
    {
        IConfigurationDefaultOverrideValue value;
        value.value = it.value().toVariant();
        value.source = defaults.source;
        target.insert(it.key(), value);
        bucket.insert(it.key());
    }
}

// 把一条属性折算成基准注册态：section（所属节点信息）、source（扩展来源）、
// defaultDefaultValue / defaultValueSource（默认值及其来源，受 configurationDefaults 覆盖影响）。
IRegisteredConfigurationPropertySchema toRegistered(const IConfigurationPropertySchema &prop,
                                                    const IConfigurationNode &node,
                                                    const QHash<QString, IConfigurationDefaultOverrideValue> &overrides)
{
    IRegisteredConfigurationPropertySchema registered;
    static_cast<IConfigurationPropertySchema &>(registered) = prop;

    // :869-874 section 恒填（字段缺省即基准 undefined）。
    registered.section =
        std::make_tuple(node.id.isEmpty() ? std::optional<QString>() : std::optional<QString>(node.id),
                        node.title.isEmpty() ? std::optional<QString>() : std::optional<QString>(node.title),
                        std::optional<int>(node.order), node.extensionInfo);
    // :880 source = 扩展来源。
    registered.source = node.extensionInfo
                            ? std::optional<ConfigurationDefaultSource>(ConfigurationDefaultSource(*node.extensionInfo))
                            : std::optional<ConfigurationDefaultSource>();

    // :883 defaultDefaultValue = 属性声明的 default（显式 null 也是有效声明，只按 undefined 区分）。
    registered.defaultDefaultValue = prop.defaultValue.isUndefined()
                                         ? std::optional<QVariant>()
                                         : std::optional<QVariant>(prop.defaultValue.toVariant());
    std::optional<QVariant> defaultValue;
    std::optional<ConfigurationDefaultValueSource> defaultValueSource;

    // :1112-1134 updatePropertyDefaultValue：configurationDefaults 覆盖优先
    //（除非该属性禁止被扩展来源覆盖）；回落顺序为声明 default → 按类型兜底。
    const auto overrideIt = overrides.constFind(prop.key);
    if (overrideIt != overrides.constEnd())
    {
        const IConfigurationDefaultOverrideValue &overrideValue = overrideIt.value();
        const bool blockedByFlag = prop.disallowConfigurationDefault && overrideValue.source.has_value();
        if (!blockedByFlag)
        {
            defaultValue = overrideValue.value;
            defaultValueSource = overrideValue.source;
        }
    }
    if (!defaultValue.has_value())
    {
        defaultValue = registered.defaultDefaultValue;
        defaultValueSource.reset(); // 基准回落到声明 default 时清空来源
    }
    if (!defaultValue.has_value())
        defaultValue = getDefaultValue(prop.type); // :1129 兜底按类型默认值
    // 基准把最终有效默认值写回 property.default（本仓承载为 defaultValue 成员）。
    registered.defaultValue = QJsonValue::fromVariant(*defaultValue);
    registered.defaultValueSource = defaultValueSource;
    return registered;
}

void collectProperties(const IConfigurationNode &node,
                       const QHash<QString, IConfigurationDefaultOverrideValue> &overrides, bool excludedOnly,
                       QHash<QString, IRegisteredConfigurationPropertySchema> &out)
{
    for (const IConfigurationPropertySchema &prop : node.properties)
    {
        // :238 included=false 的属性不进正常表，只进 excluded 表。
        if (prop.included == excludedOnly)
            continue;
        out.insert(prop.key, toRegistered(prop, node, overrides));
    }
    for (const IConfigurationNode &sub : node.allOf)
        collectProperties(sub, overrides, excludedOnly, out);
}

// onDidUpdateConfiguration 的 properties bucket：included 键恒收；excluded 键只有挂了
// policy / policyReference / agentHost / experiment 才收（基准 :903-918 同规则）。
void collectBucketKeys(const IConfigurationNode &node, QSet<QString> &bucket)
{
    for (const IConfigurationPropertySchema &prop : node.properties)
    {
        const bool participates = prop.included || (prop.policy.has_value() && !prop.policy->name.isEmpty()) ||
                                  (prop.policyReference.has_value() && !prop.policyReference->name.isEmpty()) ||
                                  prop.agentHost.has_value() || prop.experiment.has_value();
        if (participates)
            bucket.insert(prop.key);
    }
    for (const IConfigurationNode &sub : node.allOf)
        collectBucketKeys(sub, bucket);
}

} // namespace

// 对位基准 registerJSONConfiguration（:1010-1021）：节点属性（含 allOf 递归）按 scope
// 收进 7 个 JSON schema 分桶。基准 excluded 属性在 validateAndRegisterProperties 里已从
// node.properties 删除，registerJSONConfiguration 看不到它们——这里按 included 过滤等价承载。
void ConfigurationRegistry::fillSchemaBuckets(const IConfigurationNode &node,
                                              const QHash<QString, IConfigurationDefaultOverrideValue> &overrides)
{
    for (const IConfigurationPropertySchema &prop : node.properties)
    {
        if (!prop.included)
            continue;
        updateSchema(prop.key, toRegistered(prop, node, overrides));
    }
    for (const IConfigurationNode &sub : node.allOf)
        fillSchemaBuckets(sub, overrides);
}

// 对位基准 removeFromSchema 的递归调用点（doDeregisterConfigurations :824-859）。
void ConfigurationRegistry::emptySchemaBuckets(const IConfigurationNode &node,
                                               const QHash<QString, IConfigurationDefaultOverrideValue> &overrides)
{
    for (const IConfigurationPropertySchema &prop : node.properties)
    {
        if (!prop.included)
            continue;
        removeFromSchema(prop.key, toRegistered(prop, node, overrides));
    }
    for (const IConfigurationNode &sub : node.allOf)
        emptySchemaBuckets(sub, overrides);
}

void ConfigurationRegistry::registerNode(const IConfigurationNode &configuration, bool validate,
                                         const std::optional<IExtensionInfo> &extensionInfo,
                                         const QStringList &restrictedProperties, const QString &scope)
{
    IConfigurationNode filtered =
        filterConfiguration(configuration, validate, extensionInfo, restrictedProperties, scope);
    fillSchemaBuckets(filtered, m_configurationDefaultsOverrides);
    m_nodes.push_back(filtered);
}

void ConfigurationRegistry::doRegisterConfigurations(const QList<IConfigurationNode> &configurations, bool validate,
                                                     QSet<QString> &bucket)
{
    for (const IConfigurationNode &node : configurations)
    {
        registerNode(node, validate, node.extensionInfo, node.restrictedProperties, node.scope);
        collectBucketKeys(node, bucket);
    }
}

void ConfigurationRegistry::doDeregisterConfigurations(const QList<IConfigurationNode> &configurations,
                                                       QSet<QString> &bucket)
{
    for (const IConfigurationNode &node : configurations)
    {
        // 注销侧按登记态（已过滤、已赋 scope 的节点）取键与清桶；找不到登记态时
        // 退回用传入节点（基准 doDeregisterConfigurations 不因 contributor 缺席跳过清桶）。
        const IConfigurationNode *registeredNode = nullptr;
        for (int i = m_nodes.size() - 1; i >= 0; --i)
            if (m_nodes[i].id == node.id)
            {
                registeredNode = &m_nodes[i];
                break;
            }
        const IConfigurationNode &source = registeredNode ? *registeredNode : node;
        collectBucketKeys(source, bucket);
        emptySchemaBuckets(source, m_configurationDefaultsOverrides);
        for (int i = m_nodes.size() - 1; i >= 0; --i)
            if (m_nodes[i].id == node.id)
                m_nodes.removeAt(i);
    }
}

IConfigurationNode ConfigurationRegistry::registerConfiguration(const IConfigurationNode &configuration)
{
    // 对位基准 :479-482 registerConfiguration：转调 registerConfigurations(validate=true)，
    // 返回入参 configuration 本身（基准同）。
    registerConfigurations(QList<IConfigurationNode>{configuration}, true);
    return configuration;
}

void ConfigurationRegistry::registerConfigurations(const QList<IConfigurationNode> &configurations, bool validate)
{
    // 对位基准 :484-495 registerConfigurations：登记后无条件广播 schema 变更与
    // onDidUpdateConfiguration（bucket = 受影响键）。
    QSet<QString> bucket;
    doRegisterConfigurations(configurations, validate, bucket);
    fireSchemaChanged();
    fireUpdated(bucket, false);
}

void ConfigurationRegistry::deregisterConfigurations(const QList<IConfigurationNode> &configurations)
{
    QSet<QString> bucket;
    doDeregisterConfigurations(configurations, bucket);
    fireSchemaChanged();
    fireUpdated(bucket, false);
}

// 对位基准 configurationRegistry.ts:506-515 updateConfigurations：先注销 remove 再登记 add
//（add 走 validate=false），共用一个 bucket，只广播一对事件。
void ConfigurationRegistry::updateConfigurations(const QList<IConfigurationNode> &add,
                                                 const QList<IConfigurationNode> &remove)
{
    QSet<QString> bucket;
    doDeregisterConfigurations(remove, bucket);
    doRegisterConfigurations(add, false, bucket);
    fireSchemaChanged();
    fireUpdated(bucket, false);
}

void ConfigurationRegistry::doRegisterDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations,
                                                            QSet<QString> &bucket)
{
    for (const IConfigurationDefaults &defaults : defaultConfigurations)
    {
        m_defaultConfigurations.push_back(defaults);
        applyDefaultsEntry(m_configurationDefaultsOverrides, defaults, bucket);
    }
}

void ConfigurationRegistry::registerDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations)
{
    // 对位基准 :497-503：登记后无条件广播 schema 变更与 onDidUpdateConfiguration
    //（bucket = 被覆盖的键，defaultsOverrides = true）。
    QSet<QString> bucket;
    doRegisterDefaultConfigurations(defaultConfigurations, bucket);
    fireSchemaChanged();
    fireUpdated(bucket, true);
}

void ConfigurationRegistry::doDeregisterDefaultConfigurations(
    const QList<IConfigurationDefaults> &defaultConfigurations, QSet<QString> &bucket)
{
    bool changed = false;
    for (const IConfigurationDefaults &defaults : defaultConfigurations)
    {
        for (int i = m_defaultConfigurations.size() - 1; i >= 0; --i)
        {
            const IConfigurationDefaults &existing = m_defaultConfigurations.at(i);
            if (isConfigurationDefaultSourceEquals(existing.source, defaults.source) &&
                existing.overrides == defaults.overrides)
            {
                m_defaultConfigurations.removeAt(i);
                changed = true;
            }
        }
        // 对位基准 doDeregisterDefaultConfigurations：只有覆盖表里存在的键才进 bucket。
        for (auto it = defaults.overrides.constBegin(); it != defaults.overrides.constEnd(); ++it)
            if (m_configurationDefaultsOverrides.contains(it.key()))
                bucket.insert(it.key());
    }
    if (!changed)
        return;
    // 注销后按剩余 default configurations 重建覆盖表（顺序语义与基准一致）。
    m_configurationDefaultsOverrides.clear();
    for (const IConfigurationDefaults &defaults : m_defaultConfigurations)
    {
        QSet<QString> ignored;
        applyDefaultsEntry(m_configurationDefaultsOverrides, defaults, ignored);
    }
}

void ConfigurationRegistry::deregisterDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations)
{
    // 对位基准 :505-510：注销后广播 schema 变更与 onDidUpdateConfiguration
    //（bucket = 被移除覆盖的键，defaultsOverrides = true）。
    QSet<QString> bucket;
    doDeregisterDefaultConfigurations(defaultConfigurations, bucket);
    fireSchemaChanged();
    fireUpdated(bucket, true);
}

// 对位基准 configurationRegistry.ts:779-795 deltaConfiguration：defaults 先删后增、
// configurations 先删后增（validate=false），共用一个 bucket，只广播一对事件；
// defaultsOverrides 仅在 touched defaults 时为 true。
void ConfigurationRegistry::deltaConfiguration(const IConfigurationDelta &delta)
{
    QSet<QString> bucket;
    bool defaultsOverrides = false;
    if (!delta.removedDefaults.isEmpty())
    {
        doDeregisterDefaultConfigurations(delta.removedDefaults, bucket);
        defaultsOverrides = true;
    }
    if (!delta.addedDefaults.isEmpty())
    {
        doRegisterDefaultConfigurations(delta.addedDefaults, bucket);
        defaultsOverrides = true;
    }
    if (!delta.removedConfigurations.isEmpty())
        doDeregisterConfigurations(delta.removedConfigurations, bucket);
    if (!delta.addedConfigurations.isEmpty())
        doRegisterConfigurations(delta.addedConfigurations, false, bucket);
    fireSchemaChanged();
    fireUpdated(bucket, defaultsOverrides);
}

QList<IConfigurationDefaults> ConfigurationRegistry::getRegisteredDefaultConfigurations() const
{
    return m_defaultConfigurations;
}

QHash<QString, IConfigurationDefaultOverrideValue> ConfigurationRegistry::getConfigurationDefaultsOverrides() const
{
    return m_configurationDefaultsOverrides;
}

// 对位基准 configurationRegistry.ts:777 notifyConfigurationSchemaUpdated：只广播
// onDidSchemaChange，不发 onDidUpdateConfiguration（基准同）。
void ConfigurationRegistry::notifyConfigurationSchemaUpdated(const QList<IConfigurationNode> &configurations)
{
    (void)configurations; // 基准签名保留 ...configurations 形参，实现只 fire。
    fireSchemaChanged();
}

QList<IConfigurationNode> ConfigurationRegistry::getConfigurations() const { return m_nodes; }

QHash<QString, IRegisteredConfigurationPropertySchema> ConfigurationRegistry::getConfigurationProperties() const
{
    QHash<QString, IRegisteredConfigurationPropertySchema> result;
    for (const IConfigurationNode &node : m_nodes)
        collectProperties(node, m_configurationDefaultsOverrides, /*excludedOnly=*/false, result);
    return result;
}

// 对位基准 configurationRegistry.ts:167：策略名 → 拥有该策略的设置键（先登记者拥有）。
QHash<base::PolicyName, QString> ConfigurationRegistry::getPolicyConfigurations() const
{
    QHash<base::PolicyName, QString> result;
    for (const IConfigurationPropertySchema &prop : getAllConfigurationProperties(m_nodes))
    {
        if (!prop.policy.has_value() || prop.policy->name.isEmpty())
            continue;
        if (!result.contains(prop.policy->name))
            result.insert(prop.policy->name, prop.key);
    }
    return result;
}

// 对位基准 configurationRegistry.ts:172：策略名 → 引用它的设置键集合。
QHash<base::PolicyName, QSet<QString>> ConfigurationRegistry::getPolicyReferenceConfigurations() const
{
    QHash<base::PolicyName, QSet<QString>> result;
    for (const IConfigurationPropertySchema &prop : getAllConfigurationProperties(m_nodes))
        if (prop.policyReference.has_value() && !prop.policyReference->name.isEmpty())
            result[prop.policyReference->name].insert(prop.key);
    return result;
}

// 对位基准 configurationRegistry.ts:180：设置键 → agent host 同步描述子。
QHash<QString, IAgentHostConfigurationSync> ConfigurationRegistry::getAgentHostSyncConfigurations() const
{
    QHash<QString, IAgentHostConfigurationSync> result;
    for (const IConfigurationPropertySchema &prop : getAllConfigurationProperties(m_nodes))
        if (prop.agentHost.has_value())
            result.insert(prop.key, *prop.agentHost);
    return result;
}

QHash<QString, IRegisteredConfigurationPropertySchema> ConfigurationRegistry::getExcludedConfigurationProperties() const
{
    QHash<QString, IRegisteredConfigurationPropertySchema> result;
    for (const IConfigurationNode &node : m_nodes)
        collectProperties(node, m_configurationDefaultsOverrides, /*excludedOnly=*/true, result);
    return result;
}

void ConfigurationRegistry::registerOverrideIdentifiers(const QStringList &identifiers)
{
    // 对位基准 :786-790：doRegisterOverrideIdentifiers（去重收集）+
    // updateOverridePropertyPatternKey（逐标识符 [id] 条目回填分桶）+ 只广播 onDidSchemaChange。
    for (const QString &id : identifiers)
        if (!m_overrideIdentifiers.contains(id))
            m_overrideIdentifiers.push_back(id);
    updateOverridePropertyPatternKey();
    fireSchemaChanged();
}

QStringList ConfigurationRegistry::getOverrideIdentifiers() const { return m_overrideIdentifiers; }

// 对位基准 updateSchema（configurationRegistry.ts:1022-1047）：属性恒进 allSettings，
// 再按 scope 进对应分桶；LANGUAGE_OVERRIDABLE 与 RESOURCE 同落 resourceSettings。
// 基准 LANGUAGE_OVERRIDABLE 分支还把属性写进 resourceLanguageSettingsSchema 并经
// contributionRegistry.registerSchema 注册到 vscode://schemas/settings/resourceLanguage——
// 本仓没有 contribution schema 注册服务（能力缺失），resourceLanguageSettingsSchemaId
// 常量已承载，schema 服务接入后在此补登记。
void ConfigurationRegistry::updateSchema(const QString &key, const IRegisteredConfigurationPropertySchema &property)
{
    allSettings.properties.insert(key, property);
    if (!property.scope.has_value())
        return;
    switch (*property.scope)
    {
        case configuration::ConfigurationScope::Application:
            applicationSettings.properties.insert(key, property);
            break;
        case configuration::ConfigurationScope::Machine: machineSettings.properties.insert(key, property); break;
        case configuration::ConfigurationScope::ApplicationMachine:
            applicationMachineSettings.properties.insert(key, property);
            break;
        case configuration::ConfigurationScope::MachineOverridable:
            machineOverridableSettings.properties.insert(key, property);
            break;
        case configuration::ConfigurationScope::Window: windowSettings.properties.insert(key, property); break;
        case configuration::ConfigurationScope::Resource:
        case configuration::ConfigurationScope::LanguageOverridable:
            resourceSettings.properties.insert(key, property);
            break;
    }
}

// 对位基准 removeFromSchema（configurationRegistry.ts:1049-1071）：updateSchema 的逆。
void ConfigurationRegistry::removeFromSchema(const QString &key, const IRegisteredConfigurationPropertySchema &property)
{
    allSettings.properties.remove(key);
    if (!property.scope.has_value())
        return;
    switch (*property.scope)
    {
        case configuration::ConfigurationScope::Application: applicationSettings.properties.remove(key); break;
        case configuration::ConfigurationScope::Machine: machineSettings.properties.remove(key); break;
        case configuration::ConfigurationScope::ApplicationMachine:
            applicationMachineSettings.properties.remove(key);
            break;
        case configuration::ConfigurationScope::MachineOverridable:
            machineOverridableSettings.properties.remove(key);
            break;
        case configuration::ConfigurationScope::Window: windowSettings.properties.remove(key); break;
        case configuration::ConfigurationScope::Resource:
        case configuration::ConfigurationScope::LanguageOverridable: resourceSettings.properties.remove(key); break;
    }
}

// 对位基准 registerOverridePropertyPatternKey（configurationRegistry.ts:1085-1100）：
// [id] 覆盖键的模式条目进全部 7 个分桶的 patternProperties，构造时执行一次。
// 基准末尾 fire onDidSchemaChange；构造期无订阅者，调用它以保持与基准同形。
void ConfigurationRegistry::registerOverridePropertyPatternKey()
{
    // 基准条目为 { type:'object', description, errorMessage, $ref: resourceLanguageSettingsSchemaId }；
    // $ref/errorMessage 归设置校验层承载（见 IConfigurationPropertySchema 头注），此处只载
    // type/description 等结构体已声明字段。
    IRegisteredConfigurationPropertySchema schema;
    schema.type = QStringLiteral("object");
    schema.description = QStringLiteral("Configure editor settings to be overridden for a language.");
    allSettings.patternProperties.insert(OVERRIDE_PROPERTY_PATTERN, schema);
    applicationSettings.patternProperties.insert(OVERRIDE_PROPERTY_PATTERN, schema);
    applicationMachineSettings.patternProperties.insert(OVERRIDE_PROPERTY_PATTERN, schema);
    machineSettings.patternProperties.insert(OVERRIDE_PROPERTY_PATTERN, schema);
    machineOverridableSettings.patternProperties.insert(OVERRIDE_PROPERTY_PATTERN, schema);
    windowSettings.patternProperties.insert(OVERRIDE_PROPERTY_PATTERN, schema);
    resourceSettings.patternProperties.insert(OVERRIDE_PROPERTY_PATTERN, schema);
    fireSchemaChanged();
}

// 对位基准 updateOverridePropertyPatternKey（configurationRegistry.ts:1073-1084）：
// 每个已登记 override identifier 对应一条 [id] 属性进全部 7 个分桶的 properties，
// 默认值取 configurationDefaults 覆盖表里该 [id] 键的值（基准经 updatePropertyDefaultValue）。
void ConfigurationRegistry::updateOverridePropertyPatternKey()
{
    for (const QString &identifier : m_overrideIdentifiers)
    {
        const QString overrideKey = QStringLiteral("[%1]").arg(identifier);
        IRegisteredConfigurationPropertySchema property;
        property.key = overrideKey;
        property.type = QStringLiteral("object");
        property.description = QStringLiteral("Configure settings to be overridden for %1.")
                                   .arg(getLanguageTagSettingPlainKey(identifier));
        const auto overrideIt = m_configurationDefaultsOverrides.constFind(overrideKey);
        if (overrideIt != m_configurationDefaultsOverrides.constEnd())
            property.defaultValue = QJsonValue::fromVariant(overrideIt.value().value);
        allSettings.properties.insert(overrideKey, property);
        applicationSettings.properties.insert(overrideKey, property);
        applicationMachineSettings.properties.insert(overrideKey, property);
        machineSettings.properties.insert(overrideKey, property);
        machineOverridableSettings.properties.insert(overrideKey, property);
        windowSettings.properties.insert(overrideKey, property);
        resourceSettings.properties.insert(overrideKey, property);
    }
}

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

std::unique_ptr<base::IDisposable> ConfigurationRegistry::onDidUpdateConfiguration(ConfigurationUpdateCallback callback)
{
    const quint64 id = m_nextCallbackId++;
    m_updateCallbacks.emplace_back(id, std::move(callback));
    return base::toDisposable([this, id]() {
        for (auto it = m_updateCallbacks.begin(); it != m_updateCallbacks.end(); ++it)
            if (it->first == id)
            {
                m_updateCallbacks.erase(it);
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

void ConfigurationRegistry::fireUpdated(const QSet<QString> &properties, bool defaultsOverrides)
{
    auto snapshot = m_updateCallbacks;
    for (const auto &entry : snapshot)
        if (entry.second)
            entry.second(properties, defaultsOverrides);
}

// === 基准 configurationRegistry.ts 自由函数，一比一补齐 ===

QString getConfigurationExperimentName(const QString &key, const std::optional<QString> &experimentName)
{
    return experimentName.value_or(QStringLiteral("config.") + key);
}

QString getConfigurationKeyExperimentName(const QString &key, const std::optional<QString> &experimentName,
                                          const QString &objectKey)
{
    return getConfigurationExperimentName(key, experimentName) + QLatin1Char('.') + objectKey;
}

bool isConfigurationDefaultSourceEquals(const std::optional<ConfigurationDefaultSource> &a,
                                        const std::optional<ConfigurationDefaultSource> &b)
{
    if (!a && !b)
        return true;
    if (!a || !b)
        return false;
    const QString *sa = std::get_if<QString>(&*a);
    const QString *sb = std::get_if<QString>(&*b);
    if (sa || sb)
        return sa && sb && *sa == *sb;
    const auto *ia = std::get_if<IExtensionInfo>(&*a);
    const auto *ib = std::get_if<IExtensionInfo>(&*b);
    return ia && ib && ia->id == ib->id;
}

QStringList overrideIdentifiersFromKey(const QString &key)
{
    QStringList ids;
    // 对位基准 configurationRegistry.ts:1141：先以 OVERRIDE_PROPERTY_PATTERN（自带 ^$ 锚点）
    // 做全键 test，非覆盖键（如 "foo[bar]"）基准直接返回空数组，不做局部匹配。
    static const QRegularExpression overrideRe(OVERRIDE_PROPERTY_PATTERN);
    if (!overrideRe.match(key).hasMatch())
        return ids;
    static const QRegularExpression re(QStringLiteral("\\[([^\\]]+)\\]"));
    QRegularExpressionMatchIterator it = re.globalMatch(key);
    while (it.hasNext())
    {
        const QString id = it.next().captured(1).trimmed();
        if (!id.isEmpty() && !ids.contains(id))
            ids.push_back(id);
    }
    return ids;
}

QString keyFromOverrideIdentifiers(const QStringList &overrideIdentifiers)
{
    QString result;
    for (const QString &id : overrideIdentifiers)
        result += QLatin1Char('[') + id + QLatin1Char(']');
    return result;
}

QVariant getDefaultValue(const QString &type)
{
    const QString t = type.section(QLatin1Char('|'), 0, 0).trimmed();
    if (t == QLatin1String("boolean"))
        return false;
    if (t == QLatin1String("integer") || t == QLatin1String("number"))
        return 0;
    if (t == QLatin1String("string"))
        return QString();
    if (t == QLatin1String("array"))
        return QJsonArray{};
    if (t == QLatin1String("object"))
        return QJsonObject{};
    return QVariant(); // 基准 default: null
}

QHash<QString, IRegisteredConfigurationPropertySchema>
getAllConfigurationProperties(const QList<IConfigurationNode> &configurationNode)
{
    QHash<QString, IRegisteredConfigurationPropertySchema> result;
    for (const IConfigurationNode &node : configurationNode)
    {
        for (const IConfigurationPropertySchema &p : node.properties)
        {
            IRegisteredConfigurationPropertySchema rp;
            static_cast<IConfigurationPropertySchema &>(rp) = p;
            result.insert(p.key, rp);
        }
        const QHash<QString, IRegisteredConfigurationPropertySchema> sub = getAllConfigurationProperties(node.allOf);
        for (auto it = sub.constBegin(); it != sub.constEnd(); ++it)
            result.insert(it.key(), it.value());
    }
    return result;
}

QList<QPair<QString, std::optional<configuration::ConfigurationScope>>> getScopes()
{
    // 对位基准 getScopes（configurationRegistry.ts:1208-1219）：[key, scope|undefined][]，
    // 再追加 launch/task 的 RESOURCE 作用域。
    QList<QPair<QString, std::optional<configuration::ConfigurationScope>>> scopes;
    const QHash<QString, IRegisteredConfigurationPropertySchema> props =
        ConfigurationRegistry::instance().getConfigurationProperties();
    for (auto it = props.constBegin(); it != props.constEnd(); ++it)
        scopes.append(qMakePair(it.key(), it.value().scope));
    scopes.append(qMakePair(QStringLiteral("launch"), std::optional<configuration::ConfigurationScope>(
                                                          configuration::ConfigurationScope::Resource)));
    scopes.append(qMakePair(QStringLiteral("task"), std::optional<configuration::ConfigurationScope>(
                                                        configuration::ConfigurationScope::Resource)));
    return scopes;
}

std::optional<QString> validateProperty(const QString &property, const IRegisteredConfigurationPropertySchema &schema,
                                        const std::optional<QString> &extensionId)
{
    (void)
        extensionId; // 本仓无 extension unification 白名单（product.defaultChatAgent），客观原因不承载 :1189 白名单分支
    if (property.trimmed().isEmpty()) // :1183
        return QStringLiteral("Cannot register an empty property");
    if (OVERRIDE_PROPERTY_REGEX.match(property).hasMatch()) // :1186
        return QStringLiteral("Cannot register '") + property +
               QStringLiteral(
                   "'. This matches property pattern '\\[.*\\]$' for describing language specific editor settings. Use 'configurationDefaults' contribution.");
    if (ConfigurationRegistry::instance().getConfigurationProperties().contains(property)) // :1189
        return QStringLiteral("Cannot register '") + property +
               QStringLiteral("'. This property is already registered.");
    // :1192 policy 与 policyReference 互斥。
    if (schema.policy.has_value() && schema.policyReference.has_value())
        return QStringLiteral("Cannot register '") + property +
               QStringLiteral("'. A setting must not declare both 'policy' and 'policyReference'.");
    // :1195 同一策略名只能有一个拥有者（其余设置须用 policyReference 挂靠）。
    if (schema.policy.has_value() && !schema.policy->name.isEmpty())
    {
        const QHash<base::PolicyName, QString> owners = ConfigurationRegistry::instance().getPolicyConfigurations();
        const auto owner = owners.constFind(schema.policy->name);
        if (owner != owners.constEnd())
            return QStringLiteral("Cannot register '") + property + QStringLiteral("'. The associated policy ") +
                   schema.policy->name + QStringLiteral(" is already registered with ") + owner.value() +
                   QStringLiteral(". To attach another setting to the same policy, use 'policyReference'.");
    }
    // :1198 agent host 镜像键不能被两个设置同时声明。
    if (schema.agentHost.has_value())
    {
        const QHash<QString, IAgentHostConfigurationSync> syncs =
            ConfigurationRegistry::instance().getAgentHostSyncConfigurations();
        for (auto it = syncs.constBegin(); it != syncs.constEnd(); ++it)
            if (it.value().key == schema.agentHost->key && it.key() != property)
                return QStringLiteral("Cannot register '") + property +
                       QStringLiteral("'. The agent host configuration key '") + schema.agentHost->key +
                       QStringLiteral("' is already mirrored from '") + it.key() + QStringLiteral("'.");
    }
    return std::nullopt;
}

} // namespace nextpilot::plotscope::workbench
