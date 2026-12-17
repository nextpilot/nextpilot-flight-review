#pragma once

// 对位 VSCode `src/vs/platform/policy/common/policy.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `PolicyValue`（:14）、`PolicyValueSource`（:16）、`PolicyDefinition`（:25）、
// `toSerializablePolicyDefinition`（:34）、`getRestrictedPolicyValue`（:43）、
// `IPolicyService`（:56）、`AbstractPolicyService`（:68）、`NullPolicyService`（:144）。
//
// 语言映射：
//   - `string | number | boolean` → `std::variant<QString, double, bool>`。
//   - `type: 'string' | 'number' | 'boolean'` 是字面量联合，落成 `QString`。
//   - `value?: (policyData: IPolicyData) => string | number | boolean | undefined`
//     → `std::function<std::optional<PolicyValue>(const IPolicyData &)>`，包在 `std::optional` 里表达“未给”。
//   - `Promise<T>` → 同步返回值：本仓无异步调度，调用点在装配期同步取结果，语义等价。
//   - 基准 `createDecorator<IPolicyService>('policy')` 的标识与接口同名，C++ 不能同名，
//     标识常量按仓内惯例加 `Id` 后缀。
//   - 基准 `AbstractPolicyService` 的公开数据字段 `policyDefinitions` 与接口访问器同名，
//     C++ 派生类的数据成员会隐藏基类虚函数名，故数据成员加 `Data` 后缀并注明。
//   - `Map<PolicyName, PolicyValue>` → `std::map<QString, PolicyValue>`；`Emitter` 取 `foundation::Emitter`
//     （事件机制在 base/common/event.h，C++ 侧归 foundation 命名空间）。
//
// 未实现（如实标注）：基准 policy 模块另有 8 个文件本仓不承载。
//   - IPC 与主进程四件：common/policyIpc.ts、common/fileManagedSettingsIpc.ts、
//     common/nativeManagedSettingsIpc.ts、node/nativePolicyService.ts —— 要 IChannel/IServerChannel
//     通道层与主进程宿主，本仓没有这一层。
//   - Copilot 托管设置族四件：common/copilotManagedSettings.ts、common/fileManagedSettingsService.ts、
//     common/managedSettingsFreshness.ts、node/nativeManagedSettingsService.ts —— 依赖 Copilot 账号
//     与托管设置下发，Qt 桌面端没有对应宿主。

#include "base/common/collections.h"
#include "base/common/defaultAccount.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/policy.h"
#include "platform/instantiation/common/instantiation.h"

#include <QString>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <tuple>
#include <variant>

namespace nextpilot::plotscope::policy {

// 对位 policy.ts:14 PolicyValue = string | number | boolean。
using PolicyValue = std::variant<QString, double, bool>;

// 对位 policy.ts:16 PolicyValueSource：产生生效策略值的来源族。
enum class PolicyValueSource
{
    Device,
    NativeMdm,
    ServerManagedSettings,
    FileManagedSettings,
    MixedManagedSettings,
    Account,
    AccountGate,
};

// 对位 policy.ts:25 PolicyDefinition。
struct PolicyDefinition
{
    // 基准 `type: 'string' | 'number' | 'boolean'`
    QString type;
    // 基准注释要求纯函数、可重复求值（来源归属会再次调用）
    std::optional<std::function<std::optional<PolicyValue>(const base::IPolicyData &)>> value;
    std::optional<base::IManagedSettingsPolicyDefinitions> managedSettings;
    std::optional<PolicyValue> restrictedValue;
};

// 对位 policy.ts:34 toSerializablePolicyDefinition：丢掉不可结构化克隆的 value 回调。
inline PolicyDefinition toSerializablePolicyDefinition(const PolicyDefinition &definition)
{
    PolicyDefinition serializable;
    serializable.type = definition.type;
    serializable.managedSettings = definition.managedSettings;
    serializable.restrictedValue = definition.restrictedValue;
    return serializable;
}

// 对位 policy.ts:43 getRestrictedPolicyValue：账号策略门控生效但未满足时取的值。
inline PolicyValue getRestrictedPolicyValue(const PolicyDefinition &definition)
{
    if (definition.restrictedValue.has_value())
    {
        return *definition.restrictedValue;
    }
    if (definition.type == QStringLiteral("boolean"))
    {
        return false;
    }
    if (definition.type == QStringLiteral("number"))
    {
        return 0.0;
    }
    return QString();
}

class IPolicyService;

// 对位 policy.ts:54 `export const IPolicyService = createDecorator<IPolicyService>('policy')`。
inline constexpr instantiation::ServiceIdentifier<IPolicyService> IPolicyServiceId{"policy"};

// 对位 policy.ts:56 IPolicyService。
class IPolicyService
{
public:
    virtual ~IPolicyService() = default;

    // 基准 `Event<readonly PolicyName[]>`
    virtual foundation::Event<std::vector<base::PolicyName>> onDidChange() = 0;
    virtual base::IStringDictionary<PolicyValue>
    updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &policyDefinitions) = 0;
    virtual std::optional<PolicyValue> getPolicyValue(const base::PolicyName &name) = 0;
    // 返回生效值的来源；未设置值时为空。
    virtual std::optional<PolicyValueSource> getPolicyValueSource(const base::PolicyName &name) = 0;
    virtual std::optional<base::IStringDictionary<std::tuple<PolicyDefinition, PolicyValue>>> serialize() = 0;
    virtual const base::IStringDictionary<PolicyDefinition> &policyDefinitions() const = 0;
};

// 对位 policy.ts:68 AbstractPolicyService extends Disposable implements IPolicyService。
class AbstractPolicyService : public base::Disposable, public IPolicyService
{
public:
    foundation::Event<std::vector<base::PolicyName>> onDidChange() override { return _onDidChange.event(); }

    base::IStringDictionary<PolicyValue>
    updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &policyDefinitions) override
    {
        // 基准按定义对象的引用比较（`this.policyDefinitions[name] !== definition`）。
        // C++ 无从比较对象身份（value 是 std::function），改为比较可序列化字段：
        // 仅回调被替换、其余字段不变时视为同一份定义，不触发重算。
        const auto sameDefinition = [](const PolicyDefinition &a, const PolicyDefinition &b) {
            if (a.type != b.type || a.restrictedValue != b.restrictedValue ||
                a.managedSettings.has_value() != b.managedSettings.has_value())
            {
                return false;
            }
            if (a.managedSettings.has_value())
            {
                const auto &left = *a.managedSettings;
                const auto &right = *b.managedSettings;
                if (left.size() != right.size())
                {
                    return false;
                }
                for (const auto &[key, definition] : left)
                {
                    auto found = right.find(key);
                    if (found == right.end() || found->second.type != definition.type)
                    {
                        return false;
                    }
                }
            }
            return true;
        };

        bool changed = false;
        for (const auto &[name, definition] : policyDefinitions)
        {
            auto existing = policyDefinitionsData.find(name);
            if (existing == policyDefinitionsData.end() || !sameDefinition(existing->second, definition))
            {
                policyDefinitionsData[name] = definition;
                changed = true;
            }
        }

        if (changed)
        {
            _updatePolicyDefinitions(policyDefinitionsData);
        }

        return getPolicyValues();
    }

    std::optional<PolicyValue> getPolicyValue(const base::PolicyName &name) override
    {
        auto it = m_policies.find(name);
        if (it == m_policies.end())
        {
            return std::nullopt;
        }
        return it->second;
    }

    std::optional<PolicyValueSource> getPolicyValueSource(const base::PolicyName &name) override
    {
        return getStoredPolicyValueSource(name);
    }

    std::optional<base::IStringDictionary<std::tuple<PolicyDefinition, PolicyValue>>> serialize() override
    {
        base::IStringDictionary<std::tuple<PolicyDefinition, PolicyValue>> result;
        for (const auto &[name, definition] : policyDefinitionsData)
        {
            auto value = m_policies.find(name);
            if (value == m_policies.end())
            {
                continue;
            }
            result[name] = std::make_tuple(toSerializablePolicyDefinition(definition), value->second);
        }
        return result;
    }

    // 基准 `public policyDefinitions`（数据字段）；C++ 与接口访问器同名会互相隐藏，故加 Data 后缀。
    base::IStringDictionary<PolicyDefinition> policyDefinitionsData;

    const base::IStringDictionary<PolicyDefinition> &policyDefinitions() const override
    {
        return policyDefinitionsData;
    }

protected:
    base::IStringDictionary<PolicyValue> getPolicyValues()
    {
        base::IStringDictionary<PolicyValue> result;
        for (const auto &[name, value] : m_policies)
        {
            result[name] = value;
        }
        return result;
    }

    bool updatePolicyValue(const base::PolicyName &name, const std::optional<PolicyValue> &value,
                           PolicyValueSource source = PolicyValueSource::Device)
    {
        if (!value.has_value())
        {
            const bool valueDeleted = m_policies.erase(name) > 0;
            const bool sourceDeleted = m_policyValueSources.erase(name) > 0;
            return valueDeleted || sourceDeleted;
        }

        auto existing = m_policies.find(name);
        const bool valueChanged = existing == m_policies.end() || !(existing->second == *value);
        const auto existingSource = getStoredPolicyValueSource(name);
        const bool sourceChanged = !existingSource.has_value() || *existingSource != source;
        if (!valueChanged && !sourceChanged)
        {
            return false;
        }

        m_policies[name] = *value;
        m_policyValueSources[name] = source;
        return true;
    }

    void clearPolicyValues()
    {
        m_policies.clear();
        m_policyValueSources.clear();
    }

    virtual void _updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &policyDefinitions) = 0;

    // 基准 policy.ts:68-80 的 `protected policies` / `protected _onDidChange`：
    // 派生服务直接整表替换并自行发变化（FilePolicyService 就是这么写的），故同处 protected。
    std::map<base::PolicyName, PolicyValue> m_policies;
    std::map<base::PolicyName, PolicyValueSource> m_policyValueSources;
    foundation::Emitter<std::vector<base::PolicyName>> _onDidChange;

private:
    std::optional<PolicyValueSource> getStoredPolicyValueSource(const base::PolicyName &name)
    {
        if (m_policies.find(name) == m_policies.end())
        {
            return std::nullopt;
        }
        auto source = m_policyValueSources.find(name);
        if (source == m_policyValueSources.end())
        {
            return PolicyValueSource::Device;
        }
        return source->second;
    }
};

// 对位 policy.ts:144 NullPolicyService implements IPolicyService。
class NullPolicyService : public IPolicyService
{
public:
    foundation::Event<std::vector<base::PolicyName>> onDidChange() override
    {
        return foundation::eventNone<std::vector<base::PolicyName>>();
    }
    base::IStringDictionary<PolicyValue>
    updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &) override
    {
        return {};
    }
    std::optional<PolicyValue> getPolicyValue(const base::PolicyName &) override { return std::nullopt; }
    std::optional<PolicyValueSource> getPolicyValueSource(const base::PolicyName &) override { return std::nullopt; }
    std::optional<base::IStringDictionary<std::tuple<PolicyDefinition, PolicyValue>>> serialize() override
    {
        return std::nullopt;
    }
    const base::IStringDictionary<PolicyDefinition> &policyDefinitions() const override { return m_policyDefinitions; }

private:
    base::IStringDictionary<PolicyDefinition> m_policyDefinitions;
};

} // namespace nextpilot::plotscope::policy
