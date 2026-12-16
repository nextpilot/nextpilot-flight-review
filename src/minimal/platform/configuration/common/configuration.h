#pragma once

// 对位 VSCode platform/configuration/common/configuration.ts 的 IConfigurationService 契约。
// 方法名/参数语义对齐基准；Promise<T> → 同步返回、Event<T> → 回调句柄、泛型 T → QJsonValue
// 均为 C++ vs TS 语言差异（合法例外），功能语义一致。

#include "base/common/lifecycle.h"                               // IDisposable（Event 订阅句柄，语言差异承载）
#include "platform/configuration/common/configurationRegistry.h" // ConfigurationScope / IConfigurationNode（归位基准）
#include "platform/instantiation/common/instantiation.h"

#include <QJsonObject>
#include <QObject>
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

// QJsonValue 具化便利名（对位 std::string = basic_string<char>：模板具化简写，非等效承载者）。
using ConfigInspect = IConfigurationValue<QJsonValue>;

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
