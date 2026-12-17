#include "platform/policy/common/multiplexPolicyService.h"

#include "base/common/event.h"

#include <set>
#include <utility>

namespace nextpilot::plotscope::policy {

MultiplexPolicyService::MultiplexPolicyService(std::vector<IPolicyService *> policyServices,
                                               log::ILogService *logService)
    : m_policyServices(std::move(policyServices)), m_logService(logService)
{
    updatePolicies();

    std::vector<foundation::Event<std::vector<base::PolicyName>>> changes;
    changes.reserve(m_policyServices.size());
    for (IPolicyService *service : m_policyServices)
    {
        changes.push_back(service->onDidChange());
    }

    registerDisposable(foundation::anyEvent<std::vector<base::PolicyName>>(
                           changes)([this](const std::vector<base::PolicyName> &names) {
                           updatePolicies();
                           _onDidChange.fire(names);
                       }).release());
}

base::IStringDictionary<PolicyValue>
MultiplexPolicyService::updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &policyDefinitions)
{
    _updatePolicyDefinitions(policyDefinitions);
    return getPolicyValues();
}

void MultiplexPolicyService::_updatePolicyDefinitions(
    const base::IStringDictionary<PolicyDefinition> &policyDefinitions)
{
    for (IPolicyService *service : m_policyServices)
    {
        service->updatePolicyDefinitions(policyDefinitions);
    }
    updatePolicies();
}

void MultiplexPolicyService::updatePolicies()
{
    clearPolicyValues();

    std::vector<base::PolicyName> updated;
    for (IPolicyService *service : m_policyServices)
    {
        const base::IStringDictionary<PolicyDefinition> &definitions = service->policyDefinitions();
        for (const auto &entry : definitions)
        {
            const base::PolicyName &name = entry.first;
            policyDefinitionsData[name] = entry.second;

            const std::optional<PolicyValue> value = service->getPolicyValue(name);
            if (!value.has_value())
            {
                continue;
            }
            updated.push_back(name);
            // 基准传的是 `service.getPolicyValueSource(name)`（可为 undefined，落回默认 Device）。
            updatePolicyValue(name, value, service->getPolicyValueSource(name).value_or(PolicyValueSource::Device));
        }
    }

    std::set<base::PolicyName> changed;
    for (const base::PolicyName &key : updated)
    {
        if (!changed.insert(key).second && m_logService)
        {
            m_logService->warn(
                QStringLiteral("MultiplexPolicyService#_updatePolicyDefinitions - Found overlapping keys in policy "
                               "services: %1")
                    .arg(key));
        }
    }
}

} // namespace nextpilot::plotscope::policy
