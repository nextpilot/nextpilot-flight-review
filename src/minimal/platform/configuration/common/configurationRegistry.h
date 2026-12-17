#pragma once

// 对位 VSCode platform/configuration/common/configurationRegistry.ts：
// ConfigurationScope / IConfigurationPropertySchema / IConfigurationNode 集中于此。
// 三契约原先错放在 workbench/common/contributions.h 与 configuration.h，按 1:1
// 归位到基准 configurationRegistry 对应文件；namespace 归属差异属 C++ / TS 语言
// 差异（TS module vs C++ namespace），保留原 namespace 以免破坏语义与消费者。

#include "base/common/lifecycle.h" // IDisposable（Event 订阅句柄，语言差异承载）

#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <functional>
#include <memory>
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

// 对位基准 configurationRegistry.ts:411 ConfigurationDefaultValueSource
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

// 对位基准 configurationRegistry.ts:225 IConfigurationPropertySchema。
// contributes.configuration[] —— 设置属性声明（设置 UI 归工作台 Settings editor）。
// key 是全局扁平点号键（如 "plot.lineWidth"）；scope 缺省 window，字段白名单，
// 禁 tab/section/horizontal 布局节点——排版归工作台。
struct IConfigurationPropertySchema
{
    QString key;  // settings 存储键原文（点号键或 app/ 前缀键皆可；parser 内去重）
    QString type; // boolean | number | string | object | array（enum 用 enumValues 表达）
    QJsonValue defaultValue;
    QStringList enumValues;
    QStringList enumDescriptions;
    double minimum = 0.0; // hasMinimum/hasMaximum 区分「未给」与「给了 0」
    bool hasMinimum = false;
    double maximum = 0.0;
    bool hasMaximum = false;
    QString pattern;
    QString description;
    QString markdownDescription;
    QString scope; // VSCode ConfigurationScope 值（缺省 window），参与合并分层
    int order = 0;
    QString editPresentation; // "multiline" → 多行控件
    QString category;         // 设置目录分组标题
};

// 对位基准 configurationRegistry.ts:368 IConfigurationNode。
// 一组设置（VSCode contributes.configuration 的一个条目）：目录按 (order, title) 排。
struct IConfigurationNode
{
    // id 对位基准 IConfigurationNode.id（configurationRegistry.ts:368）；基准 TOC 以
    // g.id === anchorId 定位分组，本仓 openSettings(section) 沿用同一语义。
    QString id;
    QString title;
    QString iconId;
    int order = 0;
    QList<IConfigurationPropertySchema> properties; // 只留整条校验通过的属性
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

// 对位基准 configurationRegistry.ts:225 IConfigurationPropertySchema（注册态，含基准
// IRegisteredConfigurationPropertySchema 的额外字段）。
struct IRegisteredConfigurationPropertySchema : IConfigurationPropertySchema
{
    bool policy = false;
    int orderRegistered = 0;
};

// 对位基准 configurationRegistry.ts:86 IConfigurationRegistry（工作台基础功能：
// 配置集中注册中心）。C++ 承载：Event 用 std::function 回调集合（语言差异），
// IStringDictionary 用 QHash<QString, ...>。保留工作台实际用到的核心方法对位；
// policy/agentHostSync 等深度机制本仓无对应物，属"暂时用不上不搬"。
class IConfigurationRegistry
{
public:
    virtual ~IConfigurationRegistry() = default;

    // 对位基准 registerConfiguration(configuration, validate=true)。
    virtual IConfigurationNode registerConfiguration(const IConfigurationNode &configuration, bool validate = true) = 0;
    // 对位基准 registerConfigurations(configurations, validate=true)。
    virtual void registerConfigurations(const QList<IConfigurationNode> &configurations, bool validate = true) = 0;
    virtual void deregisterConfigurations(const QList<IConfigurationNode> &configurations) = 0;
    virtual void registerOverrideIdentifiers(const QStringList &identifiers) = 0;
    virtual QList<IConfigurationNode> getConfigurations() const = 0;
    virtual QHash<QString, IRegisteredConfigurationPropertySchema> getConfigurationProperties() const = 0;
    virtual QStringList getOverrideIdentifiers() const = 0;

    // 对位基准 onDidSchemaChange: Event<void>。C++ 承载：订阅返回 IDisposable 句柄
    // （对齐基准 Event 订阅返回 Disposable），dispose 撤销本次订阅。
    using SchemaChangeCallback = std::function<void()>;
    virtual std::unique_ptr<base::IDisposable> onDidSchemaChange(SchemaChangeCallback callback) = 0;
};

// 对位基准 configurationRegistry.ts:ConfigurationRegistry 的 C++ 轻量实现（单例，
// headless 可链）：登记 contributes.configuration 节点，汇总扁平属性表供配置服务消费。
class ConfigurationRegistry final : public IConfigurationRegistry
{
public:
    static ConfigurationRegistry &instance();

    IConfigurationNode registerConfiguration(const IConfigurationNode &configuration, bool validate = true) override;
    void registerConfigurations(const QList<IConfigurationNode> &configurations, bool validate = true) override;
    void deregisterConfigurations(const QList<IConfigurationNode> &configurations) override;
    void registerOverrideIdentifiers(const QStringList &identifiers) override;
    QList<IConfigurationNode> getConfigurations() const override;
    QHash<QString, IRegisteredConfigurationPropertySchema> getConfigurationProperties() const override;
    QStringList getOverrideIdentifiers() const override;
    std::unique_ptr<base::IDisposable> onDidSchemaChange(SchemaChangeCallback callback) override;

private:
    ConfigurationRegistry() = default;
    void fireSchemaChanged();

    QList<IConfigurationNode> m_nodes;
    QStringList m_overrideIdentifiers;
    // 带唯一 id 的回调表：dispose 句柄可按 id 撤销本次订阅（对齐基准 Event 语义）。
    std::vector<std::pair<quint64, SchemaChangeCallback>> m_schemaChangeCallbacks;
    quint64 m_nextCallbackId = 1;
};

} // namespace nextpilot::plotscope::workbench
