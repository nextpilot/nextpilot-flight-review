#pragma once

// 对位 VSCode platform/configuration/common/configurationRegistry.ts：
// ConfigurationScope / IConfigurationPropertySchema / IConfigurationNode 集中于此。
// 三契约原先错放在 workbench/common/contributions.h 与 configuration.h，按 1:1
// 归位到基准 configurationRegistry 对应文件；namespace 归属差异属 C++ / TS 语言
// 差异（TS module vs C++ namespace），保留原 namespace 以免破坏语义与消费者。

#include "base/common/lifecycle.h" // IDisposable（Event 订阅句柄，语言差异承载）
#include "base/common/policy.h"    // IPolicy / IPolicyReference / ManagedSettingValue（对位基准 base/common/policy.ts）

#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <functional>
#include <memory>
#include <tuple>
#include <utility>
#include <optional>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::configuration {

// 对位基准 configurationRegistry.ts:193 ConfigurationScope（7 值，不豁免，1:1 正面补齐）。
// 基准是 const enum 从 1 起：APPLICATION=1 / MACHINE / APPLICATION_MACHINE / WINDOW /
// RESOURCE / LANGUAGE_OVERRIDABLE / MACHINE_OVERRIDABLE。本仓用 enum class 显式赋值对位，
// 让枚举数值本身与基准一致（C++ 承载语言差异，值语义不变）。
//
// 基准语义：scope 是注册期声明元数据，决定一个配置项"能在哪些 ConfigurationTarget 层被设置"。
// 本仓三层物理存储（app/ws/doc）是这些 scope 的落盘承载：
//   Application         → app（用户偏好，跨工作区：主题/语言/启用扩展）
//   Machine             → app（本机，user-local/remote；本仓单机收敛 app）
//   ApplicationMachine  → app（应用+机器，default profile 用户偏好）
//   Window              → ws （窗口/会话态：几何/dock/最近打开的源）
//   Resource            → doc（具体资源/工作区，可分享：布局/曲线/时间窗）
//   LanguageOverridable → doc（资源级，可按语言覆盖；本仓语言覆盖收敛 doc）
//   MachineOverridable  → ws/d（机器级但可 workspace/folder 覆盖；本仓可落 ws 或 doc）
// 七个值各有独立的落盘层映射（见 storageLayerFor）与基准字符串表达（见 parseScope），非空壳。
enum class ConfigurationScope : int
{
    Application = 1,
    Machine = 2,
    ApplicationMachine = 3,
    Window = 4,
    Resource = 5,
    LanguageOverridable = 6,
    MachineOverridable = 7
};

// 对位基准 configurationRegistry.ts:1235 parseScope(scope: string): ConfigurationScope。
// 已知值按基准映射，未知/空串回落 Window（基准 default 分支）。
ConfigurationScope parseScope(const QString &scope);

// 对位基准 ConfigurationScope 的字符串表达（parseScope 的逆，供 inspect/诊断回显）。
QString configurationScopeToString(ConfigurationScope scope);

// 本仓承载：把基准 7 值 scope 映射到物理存储层（app/ws/doc 三值中的一者）。
// 这是豁免撤销后的落盘承载——7 个语义值仍落到本仓既有三层，但每个值都有
// 独立的可写 target 语义（见下），不是丢弃信息的空壳枚举。
// 判据：基准 1.148.0 全库没有 StorageLayer 相关类名/枚举名，configurationRegistry.ts
// 只有 :193 ConfigurationScope 一个 scope 枚举，没有"落盘三层"这一层；本仓文件设置
// 写入物理文件时需区分 app/workspace/document 三个可写目标，属承载差异，保留本名。
enum class ConfigurationStorageLayer
{
    App,
    Workspace,
    Document
};
ConfigurationStorageLayer storageLayerFor(ConfigurationScope scope);

} // namespace nextpilot::plotscope::configuration

namespace nextpilot::plotscope::workbench {

// === 以下为基准 configurationRegistry.ts 的数据契约，一比一补齐（部分当前无使用者）===

// 对位基准 configurationRegistry.ts:19 EditPresentationTypes（enum，值为字符串）。
// C++ 以 enum class 承载，值语义对齐（multilineText / singlelineText）。
enum class EditPresentationTypes
{
    Multiline = 0, // 'multilineText'
    Singleline = 1 // 'singlelineText'
};

inline QString editPresentationTypesToString(EditPresentationTypes t)
{
    switch (t)
    {
        case EditPresentationTypes::Multiline: return QStringLiteral("multilineText");
        case EditPresentationTypes::Singleline: return QStringLiteral("singlelineText");
    }
    return {};
}

// 对位基准 configurationRegistry.ts:77 AgentHostConfigurationSyncScope（const enum，字符串值）。
enum class AgentHostConfigurationSyncScope
{
    All = 0,    // 'all'
    Local = 1,  // 'local'
    Ambient = 2 // 'ambient'
};

inline QString agentHostConfigurationSyncScopeToString(AgentHostConfigurationSyncScope s)
{
    switch (s)
    {
        case AgentHostConfigurationSyncScope::All: return QStringLiteral("all");
        case AgentHostConfigurationSyncScope::Local: return QStringLiteral("local");
        case AgentHostConfigurationSyncScope::Ambient: return QStringLiteral("ambient");
    }
    return {};
}

// 对位基准 configurationRegistry.ts:363 IExtensionInfo。
struct IExtensionInfo
{
    QString id;
    std::optional<QString> displayName; // displayName?: string
};

// 对位基准 configurationRegistry.ts:381 ConfigurationDefaultSource = IExtensionInfo | string。
// C++ 以 std::variant 承载联合类型（一比一，非降级）。
using ConfigurationDefaultSource = std::variant<IExtensionInfo, QString>;

// 对位基准 configurationRegistry.ts:412 ConfigurationDefaultValueSource
// = ConfigurationDefaultSource | Map<string, ConfigurationDefaultSource>。
using ConfigurationDefaultValueSource =
    std::variant<ConfigurationDefaultSource, QMap<QString, ConfigurationDefaultSource>>;

// 对位基准 configurationRegistry.ts:414 IConfigurationDefaults。
struct IConfigurationDefaults
{
    QJsonObject overrides; // IStringDictionary<unknown>
    std::optional<ConfigurationDefaultSource> source;
    bool donotCache = false;
    bool preventExperimentOverride = false;
};

// 对位基准 configurationRegistry.ts:433 IConfigurationDefaultOverride。
struct IConfigurationDefaultOverride
{
    QVariant value; // unknown
    std::optional<ConfigurationDefaultSource> source;
};

// 对位基准 configurationRegistry.ts:438 IConfigurationDefaultOverrideValue。
struct IConfigurationDefaultOverrideValue
{
    QVariant value; // unknown
    std::optional<ConfigurationDefaultValueSource> source;
};

// 对位基准 configurationRegistry.ts:51 IAgentHostConfigurationSync。
// transform/derivedKeys 的 (value: unknown) => unknown → std::function<QVariant(const QVariant &)>。
// 基准这两处在 :64 transform / :71 derivedKeys 都是**成员内联匿名函数类型**，1.148.0 全库
// 零个具名 AgentHostTransform；本类型只为让两个字段共用同一签名而具名，属承载差异，保留本名。
using AgentHostTransform = std::function<QVariant(const QVariant &)>;
struct IAgentHostConfigurationSync
{
    QString key;
    std::optional<AgentHostTransform> transform;
    QMap<QString, AgentHostTransform> derivedKeys;
    AgentHostConfigurationSyncScope scope = AgentHostConfigurationSyncScope::All;
};

// 对位基准 configurationRegistry.ts:28 ManagedSettingsPresentationValue
// = ManagedSettingValue | readonly string[] | Readonly<Record<string, readonly string[]>>。
// 本仓无 policy/ManagedSettingValue 对位物，以其基准来源 QVariant 承载第一支；后两支按结构承载。
using ManagedSettingsPresentationValue = std::variant<QVariant, QStringList, QMap<QString, QStringList>>;

// 对位基准 configurationRegistry.ts:225 IConfigurationPropertySchema（extends IJSONSchema）。
// contributes.configuration[] —— 设置属性声明（设置 UI 归工作台 Settings editor）。
// key 是全局扁平点号键（如 "plot.lineWidth"）；scope 缺省 window，字段白名单，
// 禁 tab/section/horizontal 布局节点——排版归工作台。
//
// 字段严格按基准逐一承载。基准归属于 JSON Schema（IJSONSchema）的 $ref/errorMessage
// 等 schema 校验字段由设置校验层承载，不在结构体里重复声明；policy / policyReference /
// managedSettingsPresentation 依赖的 IPolicy 族已在 base/common/policy.h 一比一存在，
// 故这些字段按基准原样声明，不再以"缺依赖子系统"为由省字段。
struct IConfigurationPropertySchema
{
    QString key;             // 本仓承载：settings 存储键原文（基准 IJSONSchema 无 key，parser 用对象键承载）
    QString type;            // boolean | integer | number | string | object | array | null（可 '|' 分隔多类型）
    QJsonValue defaultValue; // 对位 IJSONSchema.default（`default` 是 C++ 关键字，成员名承载为 defaultValue）
    QStringList enumValues;  // 对位 IJSONSchema.enum（`enum` 是 C++ 关键字，成员名承载为 enumValues）
    QStringList enumDescriptions;
    double minimum = 0.0; // hasMinimum/hasMaximum 区分「未给」与「给了 0」
    bool hasMinimum = false;
    double maximum = 0.0;
    bool hasMaximum = false;
    QString pattern;
    QString description;
    QString markdownDescription;
    // 对位基准 :227 scope?: ConfigurationScope（未声明时登记期继承节点/上级 scope）。
    std::optional<configuration::ConfigurationScope> scope;
    int order = 0;
    // 对位基准 :282 editPresentation?: EditPresentationTypes。
    std::optional<EditPresentationTypes> editPresentation;
    QString category; // 本仓承载：设置目录分组标题

    // 以下为基准 IConfigurationPropertySchema 直接声明字段（configurationRegistry.ts:227-360）。
    bool restricted = false;                       // :233 仅可信源读取
    bool included = true;                          // :238 false 时从 registry 排除（默认包含）
    bool deprecationMessageShowInSettings = false; // :244
    QStringList tags;                              // :251 如 "experimental"
    bool ignoreSync = false;                       // :256
    bool disallowSyncIgnore = false;               // :261
    bool disallowConfigurationDefault = false;     // :266
    QStringList enumItemLabels;                    // :271
    QStringList keywords;                          // :276 搜索关键字
    QString deprecationMessage;                    // IJSONSchema：弃用提示
    QString markdownDeprecationMessage;            // IJSONSchema：弃用提示（markdown）

    // :294 policy?: IPolicy —— 该设置可被系统级策略覆盖；一个策略名只能由一个设置拥有。
    std::optional<base::IPolicy> policy;
    // :301 policyReference?: IPolicyReference —— 该设置受另一个设置拥有的策略治理（与 policy 互斥）。
    std::optional<base::IPolicyReference> policyReference;
    // :304 policyValueDescription?: (policyValue: unknown, configuredValue: unknown) => string。
    // 语言差异：TS 可选函数值 → std::function；空 std::function 即基准 undefined。
    std::function<QString(const QVariant &, const QVariant &)> policyValueDescription;
    // :310 managedSettingsPresentation?: (read: (key) => ManagedSettingValue | undefined, localValue?: unknown)
    //        => ManagedSettingsPresentationValue | undefined。
    // 语言差异：返回 undefined → std::nullopt。
    std::function<std::optional<ManagedSettingsPresentationValue>(
        const std::function<std::optional<base::ManagedSettingValue>(const QString &)> &, const QVariant &)>
        managedSettingsPresentation;
    // :317 agentHost?: IAgentHostConfigurationSync —— 全局作用域值自动镜像到 agent host 根配置。
    std::optional<IAgentHostConfigurationSync> agentHost;
    // :323 experiment?: { mode: 'startup' | 'auto'; name?: string; keyed?: boolean }。
    // 基准是成员内联匿名对象类型，无可对位的具名类型；按仓库既有承载惯例（见 policy.h 的
    // localization 注释）落成 std::tuple<mode, name, keyed>，不另造结构体名。
    std::optional<std::tuple<QString, std::optional<QString>, bool>> experiment;
    // :349 agentsWindow?: { default?: unknown; readOnly?: boolean }。同上，落成
    // std::pair<default, readOnly>（default 未给即无效 QVariant）。
    std::optional<std::pair<QVariant, bool>> agentsWindow;
};

// 对位基准 configurationRegistry.ts:368 IConfigurationNode。
// 一组设置（VSCode contributes.configuration 的一个条目）：目录按 (order, title) 排。
struct IConfigurationNode
{
    // 对位基准 IConfigurationNode 全部字段（:369-378）；iconId 为本仓承载分组图标。
    QString id;                                     // :369 基准 TOC 以 g.id === anchorId 定位分组
    int order = 0;                                  // :370
    QString type;                                   // :371 本仓缺省 "object"
    QString title;                                  // :372
    QString description;                            // :373
    QString iconId;                                 // 本仓承载：分组图标
    QList<IConfigurationPropertySchema> properties; // :374 只留整条校验通过的属性
    QList<IConfigurationNode> allOf;                // :375 子分组（递归合并/注销）
    QString scope;                                  // :376 ConfigurationScope 值
    std::optional<IExtensionInfo> extensionInfo;    // :377
    QStringList restrictedProperties;               // :378
};

// 对位基准 configurationRegistry.ts:30 IConfigurationDelta。
// 配置注册表的增删差量：defaults/configurations 的 added/removed（registry 同步用）。
struct IConfigurationDelta
{
    QList<IConfigurationDefaults> removedDefaults;
    QList<IConfigurationNode> removedConfigurations;
    QList<IConfigurationDefaults> addedDefaults;
    QList<IConfigurationNode> addedConfigurations;
};

// 对位基准 configurationRegistry.ts:421 IRegisteredConfigurationPropertySchema
// = IConfigurationPropertySchema & { section?, defaultDefaultValue?, source?, defaultValueSource? }。
// 原先自造的 policy(bool)/orderRegistered(int) 两个字段已删除：基准在这一层没有它们。
struct IRegisteredConfigurationPropertySchema : IConfigurationPropertySchema
{
    // :422 section?: { id?; title?; order?; extensionInfo? }
    // 基准为成员内联匿名对象，承载为 std::tuple<id, title, order, extensionInfo>（不另造结构体名）。
    std::optional<
        std::tuple<std::optional<QString>, std::optional<QString>, std::optional<int>, std::optional<IExtensionInfo>>>
        section;
    std::optional<QVariant> defaultDefaultValue;                       // :428
    std::optional<ConfigurationDefaultSource> source;                  // :429 属性来源（扩展）
    std::optional<ConfigurationDefaultValueSource> defaultValueSource; // :430 默认值来源
};

// 对位基准 configurationRegistry.ts:86 IConfigurationRegistry（工作台基础功能：
// 配置集中注册中心）。C++ 承载：Event 用 std::function 回调集合（语言差异），
// IStringDictionary 用 QHash<QString, ...>，Map/Set 用 QHash/QSet。
// 成员顺序与基准 :91-190 一致，19 个成员全部落地（不再按"本仓用不到"裁剪）。
class IConfigurationRegistry
{
public:
    virtual ~IConfigurationRegistry() = default;

    // 对位基准 :91 registerConfiguration(configuration)。
    virtual IConfigurationNode registerConfiguration(const IConfigurationNode &configuration) = 0;
    // 对位基准 :96 registerConfigurations(configurations, validate?)。
    virtual void registerConfigurations(const QList<IConfigurationNode> &configurations, bool validate = true) = 0;
    // 对位基准 :101 deregisterConfigurations(configurations)。
    virtual void deregisterConfigurations(const QList<IConfigurationNode> &configurations) = 0;
    // 对位基准 :108 updateConfigurations({ add, remove })。
    virtual void updateConfigurations(const QList<IConfigurationNode> &add,
                                      const QList<IConfigurationNode> &remove) = 0;
    // 对位基准 :113 registerDefaultConfigurations(defaultConfigurations)。
    virtual void registerDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations) = 0;
    // 对位基准 :118 deregisterDefaultConfigurations(defaultConfigurations)。
    virtual void deregisterDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations) = 0;
    // 对位基准 :124 deltaConfiguration(delta)。
    virtual void deltaConfiguration(const IConfigurationDelta &delta) = 0;
    // 对位基准 :129 getRegisteredDefaultConfigurations()。
    virtual QList<IConfigurationDefaults> getRegisteredDefaultConfigurations() const = 0;
    // 对位基准 :134 getConfigurationDefaultsOverrides(): Map<string, IConfigurationDefaultOverrideValue>。
    virtual QHash<QString, IConfigurationDefaultOverrideValue> getConfigurationDefaultsOverrides() const = 0;
    // 对位基准 :140 notifyConfigurationSchemaUpdated(...configurations)（仅允许枚举值变更）。
    virtual void notifyConfigurationSchemaUpdated(const QList<IConfigurationNode> &configurations) = 0;
    // 对位基准 :157 getConfigurations()。
    virtual QList<IConfigurationNode> getConfigurations() const = 0;
    // 对位基准 :162 getConfigurationProperties()。
    virtual QHash<QString, IRegisteredConfigurationPropertySchema> getConfigurationProperties() const = 0;
    // 对位基准 :167 getPolicyConfigurations(): Map<PolicyName, string>（策略名 → 拥有者设置键）。
    virtual QHash<base::PolicyName, QString> getPolicyConfigurations() const = 0;
    // 对位基准 :172 getPolicyReferenceConfigurations(): Map<PolicyName, Set<string>>。
    virtual QHash<base::PolicyName, QSet<QString>> getPolicyReferenceConfigurations() const = 0;
    // 对位基准 :180 getAgentHostSyncConfigurations(): Map<string, IAgentHostConfigurationSync>。
    virtual QHash<QString, IAgentHostConfigurationSync> getAgentHostSyncConfigurations() const = 0;
    // 对位基准 :185 getExcludedConfigurationProperties()。
    virtual QHash<QString, IRegisteredConfigurationPropertySchema> getExcludedConfigurationProperties() const = 0;
    // 对位基准 :190 registerOverrideIdentifiers(identifiers)。
    virtual void registerOverrideIdentifiers(const QStringList &identifiers) = 0;
    // 对位基准 :190 之后（本仓承载顺序差异）：override 标识符查询。
    virtual QStringList getOverrideIdentifiers() const = 0;

    // 对位基准 onDidSchemaChange: Event<void>。C++ 承载：订阅返回 IDisposable 句柄
    // （对齐基准 Event 订阅返回 Disposable），dispose 撤销本次订阅。
    using SchemaChangeCallback = std::function<void()>;
    virtual std::unique_ptr<base::IDisposable> onDidSchemaChange(SchemaChangeCallback callback) = 0;

    // 对位基准 :152 onDidUpdateConfiguration: Event<{ properties: ReadonlySet<string>; defaultsOverrides?: boolean }>。
    using ConfigurationUpdateCallback = std::function<void(const QSet<QString> &properties, bool defaultsOverrides)>;
    virtual std::unique_ptr<base::IDisposable> onDidUpdateConfiguration(ConfigurationUpdateCallback callback) = 0;
};

// === 以下为基准 configurationRegistry.ts 的自由函数与常量，一比一补齐 ===

// 对位基准 configurationRegistry.ts:1138 OVERRIDE_PROPERTY_PATTERN / :1139 REGEX。
// \[identifier] 形式的语言覆盖键模式；用 QRegularExpression 承载（语言差异）。
inline const QString OVERRIDE_PROPERTY_PATTERN = QStringLiteral("^(\\[([^\\]]+)\\])+$");

// 对位基准 configurationRegistry.ts:451-452 schema id。
inline const QString resourceLanguageSettingsSchemaId = QStringLiteral("vscode://schemas/settings/resourceLanguage");
inline const QString configurationDefaultsSchemaId = QStringLiteral("vscode://schemas/settings/configurationDefaults");

// 对位基准 configurationRegistry.ts:443-449 的 7 个 scope 分桶常量。
// 基准类型是**内联匿名对象类型** `{ properties: IStringDictionary<IConfigurationPropertySchema>;
// patternProperties: IStringDictionary<IConfigurationPropertySchema> }`，在 TS 里靠结构类型
// 互相赋值；C++ 若每个常量各用一份匿名类型则无法跨桶拷贝，故给该匿名形状一个承载名
// （同 AgentHostTransform 的处理方式），字段名与基准一致。
// 值类型承载为注册态 IRegisteredConfigurationPropertySchema：基准 registerJSONConfiguration
// 存入桶的就是登记后带 section/source/默认值的同一个对象（TS 结构类型共享引用），
// C++ 值语义下必须声明为派生类型，否则切片丢字段。
// 语言差异可豁免：基准内联匿名对象类型无具名，C++ 以 struct 承载；字段名逐一对位，
// 只换实现形式，功能与结果一致（理由见上）。
struct IConfigurationSettingsSchema
{
    QHash<QString, IRegisteredConfigurationPropertySchema> properties;        // :443 properties
    QHash<QString, IRegisteredConfigurationPropertySchema> patternProperties; // :443 patternProperties
};
inline IConfigurationSettingsSchema allSettings;                // :443
inline IConfigurationSettingsSchema applicationSettings;        // :444
inline IConfigurationSettingsSchema applicationMachineSettings; // :445
inline IConfigurationSettingsSchema machineSettings;            // :446
inline IConfigurationSettingsSchema machineOverridableSettings; // :447
inline IConfigurationSettingsSchema windowSettings;             // :448
inline IConfigurationSettingsSchema resourceSettings;           // :449

// 对位基准 configurationRegistry.ts:1139 OVERRIDE_PROPERTY_REGEX = new RegExp(OVERRIDE_PROPERTY_PATTERN)。
// C++ 以 QRegularExpression 承载（与 :1138 的字符串模式同源）。
inline const QRegularExpression OVERRIDE_PROPERTY_REGEX(OVERRIDE_PROPERTY_PATTERN);

// 对位基准 configurationRegistry.ts:24 Extensions = { Configuration: 'base.contributions.configuration' }。
// C++ 无对象字面量，用同名 namespace 承载键名，读法 Extensions::Configuration 对应 Extensions.Configuration。
namespace Extensions {
inline const QString Configuration = QStringLiteral("base.contributions.configuration");
}

// 对位基准 configurationRegistry.ts:387 getConfigurationExperimentName。
QString getConfigurationExperimentName(const QString &key, const std::optional<QString> &experimentName);
// 对位基准 configurationRegistry.ts:395 getConfigurationKeyExperimentName。
QString getConfigurationKeyExperimentName(const QString &key, const std::optional<QString> &experimentName,
                                          const QString &objectKey);
// 对位基准 configurationRegistry.ts:399 isConfigurationDefaultSourceEquals。
bool isConfigurationDefaultSourceEquals(const std::optional<ConfigurationDefaultSource> &a,
                                        const std::optional<ConfigurationDefaultSource> &b);
// 对位基准 configurationRegistry.ts:1141 overrideIdentifiersFromKey。
QStringList overrideIdentifiersFromKey(const QString &key);
// 对位基准 configurationRegistry.ts:1156 keyFromOverrideIdentifiers。
QString keyFromOverrideIdentifiers(const QStringList &overrideIdentifiers);
// 对位基准 configurationRegistry.ts:1160 getDefaultValue（返回 unknown → QVariant）。
QVariant getDefaultValue(const QString &type);
// 对位基准 configurationRegistry.ts:1219 getAllConfigurationProperties。
QHash<QString, IRegisteredConfigurationPropertySchema>
getAllConfigurationProperties(const QList<IConfigurationNode> &configurationNode);
// 对位基准 configurationRegistry.ts:1208 getScopes（[key, scope|undefined][]）。
QList<QPair<QString, std::optional<configuration::ConfigurationScope>>> getScopes();
// 对位基准 configurationRegistry.ts:1182 validateProperty（返回错误信息或 null）。
std::optional<QString> validateProperty(const QString &property, const IRegisteredConfigurationPropertySchema &schema,
                                        const std::optional<QString> &extensionId = std::nullopt);

// 对位基准 configurationRegistry.ts:456 ConfigurationRegistry 的 C++ 实现：
// 登记 contributes.configuration 节点与 default configurations，汇总扁平属性表供配置服务消费。
class ConfigurationRegistry final : public IConfigurationRegistry
{
public:
    static ConfigurationRegistry &instance();

    IConfigurationNode registerConfiguration(const IConfigurationNode &configuration) override;
    void registerConfigurations(const QList<IConfigurationNode> &configurations, bool validate = true) override;
    void deregisterConfigurations(const QList<IConfigurationNode> &configurations) override;
    void updateConfigurations(const QList<IConfigurationNode> &add, const QList<IConfigurationNode> &remove) override;
    void registerDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations) override;
    void deregisterDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations) override;
    void deltaConfiguration(const IConfigurationDelta &delta) override;
    QList<IConfigurationDefaults> getRegisteredDefaultConfigurations() const override;
    QHash<QString, IConfigurationDefaultOverrideValue> getConfigurationDefaultsOverrides() const override;
    void notifyConfigurationSchemaUpdated(const QList<IConfigurationNode> &configurations) override;
    QList<IConfigurationNode> getConfigurations() const override;
    QHash<QString, IRegisteredConfigurationPropertySchema> getConfigurationProperties() const override;
    QHash<base::PolicyName, QString> getPolicyConfigurations() const override;
    QHash<base::PolicyName, QSet<QString>> getPolicyReferenceConfigurations() const override;
    QHash<QString, IAgentHostConfigurationSync> getAgentHostSyncConfigurations() const override;
    QHash<QString, IRegisteredConfigurationPropertySchema> getExcludedConfigurationProperties() const override;
    void registerOverrideIdentifiers(const QStringList &identifiers) override;
    QStringList getOverrideIdentifiers() const override;
    std::unique_ptr<base::IDisposable> onDidSchemaChange(SchemaChangeCallback callback) override;
    std::unique_ptr<base::IDisposable> onDidUpdateConfiguration(ConfigurationUpdateCallback callback) override;

private:
    ConfigurationRegistry();
    void fireSchemaChanged();
    void fireUpdated(const QSet<QString> &properties, bool defaultsOverrides);
    // 对位基准 validateAndRegisterProperties 的登记侧：过滤非法属性、补齐 section/source/
    // defaultDefaultValue、把 included=false 的属性收进 excluded 桶。
    IConfigurationNode filterConfiguration(const IConfigurationNode &configuration, bool validate,
                                           const std::optional<IExtensionInfo> &extensionInfo,
                                           const QStringList &restrictedProperties, const QString &scope);
    void registerNode(const IConfigurationNode &configuration, bool validate,
                      const std::optional<IExtensionInfo> &extensionInfo, const QStringList &restrictedProperties,
                      const QString &scope);
    // 对位基准 doRegisterConfigurations / doDeregisterConfigurations（:802-862）：
    // 只动数据不 fire，受影响键收进 bucket，由公开入口统一广播（基准同序同语义）。
    void doRegisterConfigurations(const QList<IConfigurationNode> &configurations, bool validate,
                                  QSet<QString> &bucket);
    void doDeregisterConfigurations(const QList<IConfigurationNode> &configurations, QSet<QString> &bucket);
    // 对位基准 updateSchema / removeFromSchema（:1023-1071）：按 scope 把属性放进/移出 7 个
    // JSON schema 分桶常量（allSettings 等），LANGUAGE_OVERRIDABLE 与 RESOURCE 同落 resourceSettings。
    static void updateSchema(const QString &key, const IRegisteredConfigurationPropertySchema &property);
    static void removeFromSchema(const QString &key, const IRegisteredConfigurationPropertySchema &property);
    // 对位基准 registerJSONConfiguration（:1009-1021）及其在 doDeregisterConfigurations 里的
    // removeFromSchema 递归调用点：节点属性（含 allOf）按 scope 收进/移出分桶；
    // excluded（included=false）属性基准已从 node.properties 删除，这里按 included 过滤等价承载。
    static void fillSchemaBuckets(const IConfigurationNode &node,
                                  const QHash<QString, IConfigurationDefaultOverrideValue> &overrides);
    static void emptySchemaBuckets(const IConfigurationNode &node,
                                   const QHash<QString, IConfigurationDefaultOverrideValue> &overrides);
    // 对位基准 registerOverridePropertyPatternKey（:1097-1100）/ updateOverridePropertyPatternKey
    // （:1077-1096）：[id] 覆盖键的 patternProperties 与逐标识符 properties 条目。
    void registerOverridePropertyPatternKey();
    void updateOverridePropertyPatternKey();
    // 对位基准 doRegisterDefaultConfigurations / doDeregisterDefaultConfigurations：
    // 只动数据不 fire，被覆盖键收进 bucket。
    void doRegisterDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations,
                                         QSet<QString> &bucket);
    void doDeregisterDefaultConfigurations(const QList<IConfigurationDefaults> &defaultConfigurations,
                                           QSet<QString> &bucket);

    QList<IConfigurationNode> m_nodes;
    QList<IConfigurationDefaults> m_defaultConfigurations;
    QHash<QString, IConfigurationDefaultOverrideValue> m_configurationDefaultsOverrides;
    QStringList m_overrideIdentifiers;
    // 带唯一 id 的回调表：dispose 句柄可按 id 撤销本次订阅（对齐基准 Event 语义）。
    std::vector<std::pair<quint64, SchemaChangeCallback>> m_schemaChangeCallbacks;
    std::vector<std::pair<quint64, ConfigurationUpdateCallback>> m_updateCallbacks;
    quint64 m_nextCallbackId = 1;
};

} // namespace nextpilot::plotscope::workbench
