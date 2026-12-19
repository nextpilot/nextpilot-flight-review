#pragma once

// 对位 VSCode `src/vs/base/common/policy.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `LINUX_SYSTEM_POLICY_FILE_PATH`（:11）、类型别名族（:16-23）、`IManagedSettingPolicyDefinition`
// 与 `IManagedSettingsPolicyDefinitions`（:25-29）、`PolicyCategory` 与 `PolicyCategoryData`（:31-62）、
// `IPolicy`（:64）、`IPolicyReference`（:128）与 `IExtensionConfigurationPolicyReference`（:143）。
//
// 语言映射：
//   - 基准与 defaultAccount.ts 互相引用（本文件的 `IPolicyData` 反向来自 defaultAccount.ts）：
//     C++ 不能循环 include，故此处前置声明 `IPolicyData`，其定义在 defaultAccount.h。
//   - `localize(key, 'Text')` 无本地化资源层，按仓库惯例取英文原文，落成 `LocalizedValue{key, value}`。
//   - `PolicyCategoryData: { [key in PolicyCategory]: { name: LocalizedValue } }` 这类“枚举键映射对象”
//     无 C++ 值承载，落成同名访问器返回以枚举为键的只读表（访问器属性一律改同名无参方法），
//     外层 `name` 成员在表里扁平化（表值即 LocalizedValue）。
//   - 字符串枚举 `PolicyCategory` → `enum class`（成员名与基准一致），枚举值本身是显示名，不参与比较。
//   - 模板字面量类型 `` `${number}.${number}` `` 无 C++ 承载，落成 `QString`。
//   - `readonly` 成员无运行期语义，按普通成员承载；`value?: (policyData) => ... | undefined` →
//     `std::function<QVariant(const IPolicyData &)>`（返回无效 QVariant 即基准的 undefined）。
//   - `string | number | boolean` 联合值 → `QVariant`；`Record<string, X>` → `std::map<QString, X>`。

#include <QString>
#include <QVariant>

#include <functional>
#include <map>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::base {

// 前向声明：对位 defaultAccount.ts 的 IPolicyData（见文件头“互相引用”说明）。
struct IPolicyData;

// 对位 policy.ts:11 LINUX_SYSTEM_POLICY_FILE_PATH：Linux 的系统级策略文件路径。
inline const QString LINUX_SYSTEM_POLICY_FILE_PATH = QStringLiteral("/etc/vscode/policy.json");

// 对位 policy.ts:16 PolicyName。
using PolicyName = QString;

// 对位 policy.ts:17 LocalizedValue。
struct LocalizedValue
{
    QString key;
    QString value;
};

// 对位 policy.ts:22 PolicyValue 与 :23 ManagedSettingValue。
using PolicyValue = QVariant;
using ManagedSettingValue = PolicyValue;

// 对位 policy.ts:24 ManagedSettingsData = Readonly<Record<string, ManagedSettingValue>>。
using ManagedSettingsData = std::map<QString, ManagedSettingValue>;

// 对位 policy.ts:26 IManagedSettingPolicyDefinition。
struct IManagedSettingPolicyDefinition
{
    QString type; // 'string' | 'number' | 'boolean'
};

// 对位 policy.ts:30 IManagedSettingsPolicyDefinitions = Readonly<Record<string, IManagedSettingPolicyDefinition>>。
using IManagedSettingsPolicyDefinitions = std::map<QString, IManagedSettingPolicyDefinition>;

// 对位 policy.ts:32 PolicyCategory。
enum class PolicyCategory
{
    Extensions,
    IntegratedTerminal,
    InteractiveSession,
    Telemetry,
    Update,
};

// 对位 policy.ts:40 PolicyCategoryData：各类别的显示名（基准键为 PolicyCategory 成员，外层 name 已扁平化）。
inline const std::map<PolicyCategory, LocalizedValue> &PolicyCategoryData()
{
    static const std::map<PolicyCategory, LocalizedValue> data{
        {PolicyCategory::Extensions,
         LocalizedValue{QStringLiteral("extensionsConfigurationTitle"), QStringLiteral("Extensions")}},
        {PolicyCategory::IntegratedTerminal,
         LocalizedValue{QStringLiteral("terminalIntegratedConfigurationTitle"), QStringLiteral("Integrated Terminal")}},
        {PolicyCategory::InteractiveSession,
         LocalizedValue{QStringLiteral("interactiveSessionConfigurationTitle"), QStringLiteral("Chat")}},
        {PolicyCategory::Telemetry,
         LocalizedValue{QStringLiteral("telemetryConfigurationTitle"), QStringLiteral("Telemetry")}},
        {PolicyCategory::Update, LocalizedValue{QStringLiteral("updateConfigurationTitle"), QStringLiteral("Update")}},
    };
    return data;
}

// 对位 policy.ts:68 IPolicy。
struct IPolicy
{
    PolicyName name;
    PolicyCategory category;
    QString minimumVersion;
    // `localization: { description: LocalizedValue; enumDescriptions?: LocalizedValue[] }` 是内联对象类型，
    // 基准没有具名类型可对位，承载为 (description, enumDescriptions?) 二元组，不另造结构体名。
    std::pair<LocalizedValue, std::optional<std::vector<LocalizedValue>>> localization;
    std::function<QVariant(const IPolicyData &)> value;
    std::optional<IManagedSettingsPolicyDefinitions> managedSettings;
    std::optional<QVariant> restrictedValue;
};

// 对位 policy.ts:142 IPolicyReference：只携带 owner 策略名，供设置挂靠。
struct IPolicyReference
{
    PolicyName name;
};

// 对位 policy.ts:157 IExtensionConfigurationPolicyReference：product.json 侧的挂靠写法。
struct IExtensionConfigurationPolicyReference
{
    IPolicyReference policyReference;
};

} // namespace nextpilot::plotscope::base
