#pragma once

// 对位 VSCode `src/vs/base/common/defaultAccount.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `IQuotaSnapshotData`（:10）、`ILegacyQuotaSnapshotData`（:25）、`IEntitlementsData`（:35）、
// `IPolicyData`（:66）、`ICopilotTokenInfo`（:102）、`IDefaultAccountAuthenticationProvider`（:108）、
// `IDefaultAccount`（:114）。
//
// 语言映射：
//   - `readonly` 成员无运行期语义，按普通成员承载；`key?: T` 可选字段 → `std::optional<T>`。
//   - 字面量联合 `'allow_all' | 'registry_only'` → `QString`（值语义即字符串）。
//   - `Record<string, X>` → `std::map<QString, X>`。
//   - 基准里的匿名对象字面量类型（如 `{ chat: number; completions: number }`、
//     `quota_snapshots` 的三键对象）在基准没有具名类型可对位，承载为同名可选字段上的键值表，
//     不另造结构体名。
//   - `IEntitlementsData | null` → `std::optional<...>`（可选载荷上 null 与 undefined 同义）。
//   - 本文件的 `ManagedSettingsData` 来自 policy.ts，故 include policy.h（policy.h 反向仅前向声明 IPolicyData）。

#include "base/common/policy.h"

#include <QString>

#include <map>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 defaultAccount.ts:10 IQuotaSnapshotData。
struct IQuotaSnapshotData
{
    int overage_count = 0;
    int overage_entitlement = 0;
    bool overage_permitted = false;
    std::optional<int> credits_used;
    double percent_remaining = 0;
    bool unlimited = false;
    std::optional<double> quota_reset_at;
    std::optional<bool> token_based_billing;
    std::optional<QString> entitlement;
    std::optional<int> quota_remaining;
    std::optional<bool> has_quota;
};

// 对位 defaultAccount.ts:25 ILegacyQuotaSnapshotData。
struct ILegacyQuotaSnapshotData
{
    std::optional<std::map<QString, int>> limited_user_quotas; // chat / completions
    std::optional<std::map<QString, int>> monthly_quotas;      // chat / completions
};

// 对位 defaultAccount.ts:35 IEntitlementsData。
struct IEntitlementsData : ILegacyQuotaSnapshotData
{
    QString access_type_sku;
    bool chat_enabled = false;
    QString assigned_date;
    bool can_signup_for_limited = false;
    QString copilot_plan;
    std::vector<QString> organization_login_list;
    std::optional<bool> is_staff;
    QString analytics_tracking_id;
    std::optional<QString> limited_user_reset_date;
    std::optional<QString> quota_reset_date;
    std::optional<QString> quota_reset_date_utc;
    std::optional<bool> token_based_billing;
    std::optional<bool> can_upgrade_plan;
    std::optional<bool> cloud_sessions_enabled;
    std::optional<bool> cloud_session_storage_enabled;
    std::optional<std::map<QString, IQuotaSnapshotData>> quota_snapshots; // chat / completions / premium_interactions
    std::optional<std::map<QString, QString>> endpoints;
};

// 对位 defaultAccount.ts:66 IPolicyData。
struct IPolicyData
{
    std::optional<bool> mcp;
    std::optional<bool> chat_preview_features_enabled;
    std::optional<bool> chat_agent_enabled;
    std::optional<bool> cloud_session_storage_enabled;
    std::optional<QString> mcpRegistryUrl;
    std::optional<QString> mcpAccess; // 'allow_all' | 'registry_only'
    std::optional<ManagedSettingsData> managedSettings;
    std::optional<bool> managedSettingsActive;
};

// 对位 defaultAccount.ts:102 ICopilotTokenInfo。
struct ICopilotTokenInfo
{
    std::optional<QString> sn;
    std::optional<QString> fcv1;
    std::optional<QString> st;
};

// 对位 defaultAccount.ts:108 IDefaultAccountAuthenticationProvider。
struct IDefaultAccountAuthenticationProvider
{
    QString id;
    QString name;
    bool enterprise = false;
};

// 对位 defaultAccount.ts:114 IDefaultAccount。
struct IDefaultAccount
{
    IDefaultAccountAuthenticationProvider authenticationProvider;
    QString accountName;
    QString sessionId;
    bool enterprise = false;
    std::optional<IEntitlementsData> entitlementsData;
};

} // namespace nextpilot::plotscope::base
