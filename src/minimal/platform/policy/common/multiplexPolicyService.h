#pragma once

// 对位 VSCode `src/vs/platform/policy/common/multiplexPolicyService.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `MultiplexPolicyService`（:14）：把多个策略源聚合成一个 IPolicyService。
//
// 语言映射：
//   - `Event.any(...services.map(s => s.onDidChange))` → foundation::anyEvent。
//   - `Promise.all` → 顺序同步调用：本仓策略源都是同步实现，逐个更新后统一重算，结果一致。
//   - 基准注入 `@ILogService`；本仓 log 模块只提供具体 LogService，未提供 ILogService 接口，
//     故按具体类型注入并允许为空。

#include "platform/log/common/logService.h"
#include "platform/policy/common/policy.h"

#include <QString>

#include <memory>
#include <vector>

namespace nextpilot::plotscope::policy {

// 对位 multiplexPolicyService.ts:14 MultiplexPolicyService。
class MultiplexPolicyService final : public AbstractPolicyService
{
public:
    MultiplexPolicyService(std::vector<IPolicyService *> policyServices, log::LogService *logService);

    // 基准先把定义扇出给每个源，再按最新定义重算并回全量取值。
    base::IStringDictionary<PolicyValue>
    updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &policyDefinitions) override;

protected:
    void _updatePolicyDefinitions(const base::IStringDictionary<PolicyDefinition> &policyDefinitions) override;

private:
    // 基准 updatePolicies()：清空后按源的声明顺序重新取值，重复键记警告。
    void updatePolicies();

    std::vector<IPolicyService *> m_policyServices;
    log::LogService *m_logService = nullptr;
};

} // namespace nextpilot::plotscope::policy
