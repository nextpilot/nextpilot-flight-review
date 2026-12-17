#pragma once

// 对位 VSCode platform/configuration/common/configuration.ts 的 IConfigurationService 契约。
// 方法名/参数语义对齐基准；Promise<T> → 同步返回、Event<T> → 回调句柄、泛型 T → QJsonValue
// 均为 C++ vs TS 语言差异（合法例外），功能语义一致。

#include "base/common/lifecycle.h"                               // IDisposable（Event 订阅句柄，语言差异承载）
#include "platform/configuration/common/configurationRegistry.h" // ConfigurationScope / IConfigurationNode（归位基准）
#include "platform/instantiation/common/instantiation.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <functional>
#include <memory>
#include <optional>
#include <utility>

namespace nextpilot::plotscope::configuration {

// ConfigurationScope 已按 1:1 归位到基准 platform/configuration/common/configurationRegistry.h，
// 经顶部 include 暴露，枚举值不变。

// ConfigurationService 实现（底层持久化存储）见 configurationService.h/.cpp。
// VSCode `configuration.ts` 只留接口，实现类在 `configurationService.ts`；本文件对齐前者。
// 前置声明供下方 Extensions 服务标识引用（标识指向实现类，非接口）。
class ConfigurationService;

} // namespace nextpilot::plotscope::configuration

// 显式 ServiceTypeTag 特化：标识只靠声明即可解析，避免 ServicesAccessor::get 实例化
// typeid(T) 时要求完整类型（与 environment.h / notification.h 同款做法）。
namespace nextpilot::plotscope::instantiation {
template <> struct ServiceTypeTag<configuration::ConfigurationService>
{
    static QString value() { return QStringLiteral("configurationService"); }
};
} // namespace nextpilot::plotscope::instantiation

// === workbench 侧配置读回接口（对位 configuration.ts 的 IConfigurationService 消费面）===
namespace nextpilot::plotscope::workbench {

// 对位基准 configuration.ts:41 ConfigurationTarget。C++ 用 enum class 承载（语言差异）。
// 本仓三层持久化映射：Application/User→user 层，Workspace→workspace 层，
// WorkspaceFolder→document 层；其余值保留枚举语义但不另设存储层。ConfigurationScope 7 值
// 经 storageLayerFor 收敛到同样这三层（不豁免，见 configurationRegistry.h）。
enum class ConfigurationTarget
{
    Application = 1,
    User,
    UserLocal,
    UserRemote,
    Workspace,
    WorkspaceFolder,
    Default,
    Memory
};

// 对位基准 configuration.ts:41-62 ConfigurationTargetToString。
inline QString configurationTargetToString(ConfigurationTarget target)
{
    switch (target)
    {
        case ConfigurationTarget::Application: return QStringLiteral("APPLICATION");
        case ConfigurationTarget::User: return QStringLiteral("USER");
        case ConfigurationTarget::UserLocal: return QStringLiteral("USER_LOCAL");
        case ConfigurationTarget::UserRemote: return QStringLiteral("USER_REMOTE");
        case ConfigurationTarget::Workspace: return QStringLiteral("WORKSPACE");
        case ConfigurationTarget::WorkspaceFolder: return QStringLiteral("WORKSPACE_FOLDER");
        case ConfigurationTarget::Default: return QStringLiteral("DEFAULT");
        case ConfigurationTarget::Memory: return QStringLiteral("MEMORY");
    }
    return {};
}

// 对位基准 configuration.ts:64 IConfigurationChange：变更的键与按 language override 分组。
// C++ 承载：ReadonlySet<string> → QStringList；overrides 的 [string,string[]] → QMap<QString,QStringList>。
struct IConfigurationChange
{
    QStringList keys;
    QMap<QString, QStringList> overrides;
};

// 对位基准 configuration.ts:69 IConfigurationChangeEvent：source + affectedKeys + change。
// C++ 承载：ReadonlySet<string> → QStringList，affectsConfiguration 按点号前缀判定。
struct IConfigurationChangeEvent
{
    ConfigurationTarget source = ConfigurationTarget::User;
    QStringList affectedKeys;
    IConfigurationChange change;

    bool affectsConfiguration(const QString &section) const
    {
        for (const auto &key : change.keys)
            if (key == section || key.startsWith(section + QLatin1Char('.')))
                return true;
        return false;
    }
};

// 对位基准 configuration.ts:78 IInspectValue<T>：单层来源的 value/override/overrides。
// 字段逐项对齐基准；C++ 语言差异：T 以 QJsonValue 具化、overrides 的 value 用 T；
// set 为本仓额外标志（基准以 value===undefined 判未设置，C++ 无 undefined 故显式化）。
template <typename T = QJsonValue> struct IInspectValue
{
    T value;
    std::optional<T> overrideValue; // 基准 override?: T（override 为 C++ 关键字，用 overrideValue 承载）
    struct OverrideEntry
    {
        QStringList identifiers;
        T value;
    };
    QList<OverrideEntry> overrides; // 基准 overrides?: { identifiers; value }[]
    bool set = false;               // 本仓附加：value 是否显式设置
};

// 对位基准 configuration.ts:84 IConfigurationValue<T>：键的全景视图（各层来源 + 合并结果）。
// 基准 8 个 *Value 字段与 8 个来源 inspect 字段逐项补齐；policy 用 std::optional<T> 承载 { value?: T }。
// 本仓额外字段：key/declared/declaredOwner/scope/user/workspace/document（物理存储 3 层收敛 + 设置页诊断），
// 供 inspect() 消费端使用，与基准字段并存不冲突。
template <typename T = QJsonValue> struct IConfigurationValue
{
    // === 基准字段（逐项对齐）===
    std::optional<T> defaultValue;
    std::optional<T> applicationValue;
    std::optional<T> userValue;
    std::optional<T> userLocalValue;
    std::optional<T> userRemoteValue;
    std::optional<T> workspaceValue;
    std::optional<T> workspaceFolderValue;
    std::optional<T> memoryValue;
    std::optional<T> policyValue;
    std::optional<T> value;
    std::optional<IInspectValue<T>> defaultInspect; // 基准 default?: IInspectValue<T>
    std::optional<IInspectValue<T>> application;
    std::optional<IInspectValue<T>> user;
    std::optional<IInspectValue<T>> userLocal;
    std::optional<IInspectValue<T>> userRemote;
    std::optional<IInspectValue<T>> workspace;
    std::optional<IInspectValue<T>> workspaceFolder;
    std::optional<IInspectValue<T>> memory;
    std::optional<T> policy; // 基准 policy?: { value?: T }
    QStringList overrideIdentifiers;

    // === 本仓附加（消费端依赖，物理存储承载）===
    QString key;
    bool declared = false;           // 是否仍在某 owner 的 configuration 声明中
    QString declaredOwner;           // 声明者（未声明为空串）
    QString scope;                   // 声明的 VSCode ConfigurationScope（决定哪些层参与合并）
    IInspectValue<T> userLayer;      // 物理层：User / Application
    IInspectValue<T> workspaceLayer; // 物理层：Workspace
    IInspectValue<T> documentLayer;  // 物理层：WorkspaceFolder
};

// 基准 inspect 的返回类型是 IConfigurationValue<T> 的具化（configuration.ts:84）；本仓 T 固定为
// QJsonValue，接口与实现一律写全具化名，不另立别名。

// === 对位基准 configuration.ts 的数据契约（一比一补齐，部分当前无使用者，供后续消费）===

// 对位基准 isConfigurationOverrides(obj: unknown)（configuration.ts:16）类型守卫。
// C++ 无 unknown，以 QVariant 承载；overrideIdentifier 为串、resource 为 URI（本仓 QString 路径）。
inline bool isConfigurationOverrides(const QVariant &obj)
{
    if (!obj.canConvert<QVariantMap>())
        return false;
    const QVariantMap candidate = obj.toMap();
    const auto oid = candidate.constFind(QStringLiteral("overrideIdentifier"));
    if (oid != candidate.constEnd() && !oid->canConvert<QString>())
        return false;
    const auto res = candidate.constFind(QStringLiteral("resource"));
    return res == candidate.constEnd() || res->canConvert<QString>();
}

// 对位基准 configuration.ts:25 IConfigurationOverrides。
// optional 字段用 std::optional 承载基准 `?: string | null`（resource: URI → QString 路径）。
struct IConfigurationOverrides
{
    std::optional<QString> overrideIdentifier;
    std::optional<QString> resource;
};

// 对位基准 isConfigurationUpdateOverrides(obj)（configuration.ts:28）类型守卫。
inline bool isConfigurationUpdateOverrides(const QVariant &obj)
{
    if (!obj.canConvert<QVariantMap>())
        return false;
    const QVariantMap candidate = obj.toMap();
    // 基准要求不会出现单数 overrideIdentifier，只认复数 overrideIdentifiers 数组。
    if (candidate.contains(QStringLiteral("overrideIdentifier")))
        return false;
    const auto oids = candidate.constFind(QStringLiteral("overrideIdentifiers"));
    if (oids != candidate.constEnd() && !oids->canConvert<QStringList>())
        return false;
    const auto res = candidate.constFind(QStringLiteral("resource"));
    return res == candidate.constEnd() || res->canConvert<QString>();
}

// 对位基准 configuration.ts:39 IConfigurationUpdateOverrides
// （Omit<IConfigurationOverrides,'overrideIdentifier'> & { overrideIdentifiers?: string[]|null }）。
// TS 的 Omit 映射类型在 C++ 直接落成独立具名结构（去掉 overrideIdentifier，加复数 identifiers）。
struct IConfigurationUpdateOverrides
{
    std::optional<QString> resource;
    std::optional<QStringList> overrideIdentifiers;
};

// 对位基准 configuration.ts:142 IConfigurationUpdateOptions。
struct IConfigurationUpdateOptions
{
    bool donotNotifyError = false;          // 基准默认 false
    std::optional<QString> handleDirtyFile; // 'save' | 'revert'，C++ 以串承载联合字面量
};

// 对位基准 configuration.ts:217 IOverrides。
// contents: IStringDictionary<unknown> → QJsonObject。
struct IOverrides
{
    QStringList keys;
    QJsonObject contents;
    QStringList identifiers;
};

// 对位基准 configuration.ts:210 IConfigurationModel。
// contents/raw: IStringDictionary<unknown> → QJsonObject / QJsonValue（联合承载）。
struct IConfigurationModel
{
    QJsonObject contents;
    QStringList keys;
    QList<IOverrides> overrides;
    std::optional<QJsonValue> raw; // ReadonlyArray<IStringDictionary> | IStringDictionary
};

// 对位基准 configuration.ts:223 IConfigurationData。
// UriComponents → QString（本仓 resource 统一以路径串承载）。
struct IConfigurationData
{
    IConfigurationModel defaults;
    IConfigurationModel policy;
    IConfigurationModel application;
    IConfigurationModel userLocal;
    IConfigurationModel userRemote;
    IConfigurationModel workspace;
    QList<std::pair<QString, IConfigurationModel>> folders;
};

// 对位基准 configuration.ts:233 IConfigurationCompareResult。
// overrides: [string, string[]][] → QList<std::pair<QString, QStringList>>。
struct IConfigurationCompareResult
{
    QStringList added;
    QStringList removed;
    QStringList updated;
    QList<std::pair<QString, QStringList>> overrides;
};

// === 对位基准 configuration.ts 的自由函数（配置树工具，一比一补齐）===
// 基准 IStringDictionary<unknown> → QJsonObject；冲突报告 (message)=>void → std::function<void(const QString&)>。

// 对位基准 configuration.ts:110 getConfigValueInTarget：按 scope 从 IConfigurationValue 取对应层值。
template <typename T = QJsonValue>
std::optional<T> getConfigValueInTarget(const IConfigurationValue<T> &configValue, ConfigurationTarget scope)
{
    switch (scope)
    {
        case ConfigurationTarget::Application: return configValue.applicationValue;
        case ConfigurationTarget::User: return configValue.userValue;
        case ConfigurationTarget::UserLocal: return configValue.userLocalValue;
        case ConfigurationTarget::UserRemote: return configValue.userRemoteValue;
        case ConfigurationTarget::Workspace: return configValue.workspaceValue;
        case ConfigurationTarget::WorkspaceFolder: return configValue.workspaceFolderValue;
        case ConfigurationTarget::Default: return configValue.defaultValue;
        case ConfigurationTarget::Memory: return configValue.memoryValue;
    }
    return std::nullopt;
}

// 对位基准 configuration.ts:133 isConfigured：是否已在任一可写层显式配置。
template <typename T = QJsonValue> bool isConfigured(const IConfigurationValue<T> &configValue)
{
    return configValue.applicationValue.has_value() || configValue.userValue.has_value() ||
           configValue.userLocalValue.has_value() || configValue.userRemoteValue.has_value() ||
           configValue.workspaceValue.has_value() || configValue.workspaceFolderValue.has_value();
}

// 对位基准 configuration.ts:357 getLanguageTagSettingPlainKey：去掉语言标签方括号并把 ][ 归一为 ", "。
inline QString getLanguageTagSettingPlainKey(const QString &settingKey)
{
    QString result = settingKey;
    result.remove(QRegularExpression(QStringLiteral("^\\[")));
    result.remove(QRegularExpression(QStringLiteral("]$")));
    result.replace(QRegularExpression(QStringLiteral("]\\[")), QStringLiteral(", "));
    return result;
}

// 对位基准 configuration.ts:252 addToValueTree 的内部递归（按 segments 逐级下钻并逐层写回）。
// QJsonObject 为写时复制值语义，递归返回后必须把 childObj 写回 node，否则嵌套修改丢失。
// 承载差异登记：基准 `typeof [] === 'object'` 且非 null，会把数组当下钻容器写入；Qt 的
// QJsonArray::isObject() 为 false，本仓在 !child.isObject() 分支走冲突上报。配置树的值语义
// 不接受数组作为中间容器（基准此处写入数组也是未定义行为边缘），属 C++/Qt 类型差异，登记在案。
inline void addToValueTreeImpl(QJsonObject &node, const QString &key, const QStringList &segments, int index,
                               const QJsonValue &value, const std::function<void(const QString &)> &conflictReporter)
{
    const QString &s = segments.at(index);
    const bool isLast = (index == segments.size() - 1);
    const QJsonValue child = node.value(s);

    if (isLast)
    {
        node.insert(s, value); // curr[last] = value
        return;
    }

    if (child.isUndefined())
    {
        node.insert(s, QJsonObject{}); // Object.create(null) → 空 QJsonObject
    }
    else if (child.isNull())
    {
        if (conflictReporter)
            conflictReporter(QStringLiteral("Ignoring %1 as %2 is null")
                                 .arg(key, segments.mid(0, index + 1).join(QLatin1Char('.'))));
        return;
    }
    else if (!child.isObject())
    {
        if (conflictReporter)
            conflictReporter(
                QStringLiteral("Ignoring %1 as %2 is %3")
                    .arg(key, segments.mid(0, index + 1).join(QLatin1Char('.')),
                         QString::fromUtf8(
                             QJsonDocument::fromVariant(child.toVariant()).toJson(QJsonDocument::Compact))));
        return;
    }

    QJsonObject childObj = child.toObject();
    addToValueTreeImpl(childObj, key, segments, index + 1, value, conflictReporter);
    node.insert(s, childObj);
}

// 对位基准 configuration.ts:252 addToValueTree：把单个 key（可含点号）写入配置树。
inline void addToValueTree(QJsonObject &root, const QString &key, const QJsonValue &value,
                           const std::function<void(const QString &)> &conflictReporter = {})
{
    if (key.isEmpty())
        return;
    addToValueTreeImpl(root, key, key.split(QLatin1Char('.')), 0, value, conflictReporter);
}

// 对位基准 configuration.ts:240 toValuesTree：扁平 properties → 按点号拆分的嵌套配置树。
inline QJsonObject toValuesTree(const QJsonObject &properties,
                                const std::function<void(const QString &)> &conflictReporter = {})
{
    QJsonObject root;
    for (auto it = properties.constBegin(); it != properties.constEnd(); ++it)
        addToValueTree(root, it.key(), it.value(), conflictReporter);
    return root;
}

// 对位基准 configuration.ts:289 removeFromValueTree：按点号删除键，空父节点一并清理。
inline void removeFromValueTree(QJsonObject &valueTree, const QString &key)
{
    QStringList segments = key.split(QLatin1Char('.'));
    const QString first = segments.takeFirst();
    if (segments.isEmpty())
    {
        valueTree.remove(first);
        return;
    }
    if (valueTree.contains(first))
    {
        QJsonValue child = valueTree.value(first);
        if (child.isObject() && !child.isNull())
        {
            QJsonObject childObj = child.toObject();
            removeFromValueTree(childObj, segments.join(QLatin1Char('.')));
            if (childObj.isEmpty())
                valueTree.remove(first);
            else
                valueTree.insert(first, childObj);
        }
    }
}

// 对位基准 configuration.ts:321-339 getConfigurationValue：按点号路径读取，未命中返回 defaultValue。
inline QJsonValue getConfigurationValue(const QJsonObject &config, const QString &settingPath,
                                        const QJsonValue &defaultValue = QJsonValue(QJsonValue::Undefined))
{
    QJsonValue current(config);
    for (const QString &component : settingPath.split(QLatin1Char('.')))
    {
        if (!current.isObject() || current.isNull())
            return defaultValue;
        current = current.toObject().value(component);
    }
    return current.isUndefined() ? defaultValue : current;
}

// 对位基准 configuration.ts:341 merge：递归合并 add 到 base，overwrite 控制同名非对象键覆盖，跳过 __proto__。
// 承载差异登记：基准 types.isObject([]) 为真（数组当作可递归合并对象），Qt QJsonArray 的
// isObject() 为 false，本仓对数组键走 overwrite 覆盖而非递归合并。配置 schema 的默认值/属性
// 树不出现同名数组键需深度合并的场景，属 C++/Qt 类型差异，登记在案。
inline void merge(QJsonObject &base, const QJsonObject &add, bool overwrite)
{
    for (auto it = add.constBegin(); it != add.constEnd(); ++it)
    {
        const QString &key = it.key();
        if (key == QLatin1String("__proto__"))
            continue;
        if (base.contains(key))
        {
            QJsonValue baseValue = base.value(key);
            QJsonValue addValue = it.value();
            if (baseValue.isObject() && addValue.isObject() && !baseValue.isNull() && !addValue.isNull())
            {
                QJsonObject merged = baseValue.toObject();
                merge(merged, addValue.toObject(), overwrite);
                base.insert(key, merged);
            }
            else if (overwrite)
            {
                base.insert(key, addValue);
            }
        }
        else
        {
            base.insert(key, it.value());
        }
    }
}

// 对位基准 configuration.ts:153-210 IConfigurationService。
class IConfigurationService
{
public:
    virtual ~IConfigurationService() = default;

    // 对位基准 onDidChangeConfiguration: Event<IConfigurationChangeEvent>。
    // C++ 承载：回调 + IDisposable 句柄（语言差异，同 iconRegistry.onDidChange）。
    virtual std::unique_ptr<base::IDisposable>
    onDidChangeConfiguration(std::function<void(const IConfigurationChangeEvent &)> listener) = 0;

    // 对位基准 getValue<T>()：合并读 document ← workspace ← user ← 声明默认值。
    virtual QJsonValue getValue(const QString &section) const = 0;

    // 对位基准 updateValue(key, value)：不指定 target 时 value=Undefined 清所有可写层（重置语义），
    // 否则写用户层。同步返回承载基准 Promise<void>（语言差异）。
    virtual void updateValue(const QString &key, const QJsonValue &value) = 0;

    // 对位基准 updateValue(key, value, target)：按 target 写对应层；value=Undefined 清该层。
    virtual void updateValue(const QString &key, const QJsonValue &value, ConfigurationTarget target) = 0;

    // 对位基准 inspect<T>(key)：每层来源全景（设置页"哪层覆盖了谁"的数据源）。
    virtual IConfigurationValue<QJsonValue> inspect(const QString &key) const = 0;

    // 对位基准 reloadConfiguration(target?)：从磁盘重载。
    virtual void reloadConfiguration(ConfigurationTarget target = ConfigurationTarget::User) = 0;

    // 对位基准 keys()：所有层的键。
    virtual QStringList keys() const = 0;

    // 对位基准 getConfigurationData()：配置数据快照。
    virtual QJsonObject getConfigurationData() const = 0;

    // === 以下为已登记的功能裁剪/声明面附加（基准无同名成员，见 vscode-alignment 豁免表）===
    // 设置目录读回（基准走 IConfigurationRegistry.getConfigurations()；此处为设置页声明面读回便捷口）。
    virtual QList<nextpilot::plotscope::workbench::IConfigurationNode> configurations() const = 0;

    // 残留值诊断（基准无；"残留值保留但不生效"的排障面，纯状态推导）。
    struct Diagnostic
    {
        QString key;
        QString message;
    };
    virtual QList<Diagnostic> diagnostics() const = 0;
};

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::configuration::ConfigurationService>
    ConfigurationService{"configurationService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
