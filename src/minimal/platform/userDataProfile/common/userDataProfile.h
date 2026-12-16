#pragma once

// 对位 VSCode `platform/userDataProfile/common/userDataProfile.ts` 的 `IUserDataProfile`。
// 只带本仓当前真正用到的字段：`id`（`IStorageService.hasScope(profile)` /
// `canSwitchProfile` 判断）与 `globalStorageHome`（profile 库路径，`storageMain.ts:294-300`）。
// 基准其余字段（name、useDefaultFlags、settingsResource、extensionsResource 等）等有消费者再补，
// 不预置空字段。

#include <QString>

namespace nextpilot::plotscope::storage {

// 对位基准 `DEFAULT_PROFILE_ID`（userDataProfile.ts）。
inline constexpr const char *DEFAULT_PROFILE_ID = "default";

struct IUserDataProfile
{
    QString id;
    // 对位基准 `profile.globalStorageHome`：<userDataDir>/User/globalStorage/（默认 profile）。
    QString globalStorageHome;

    // 对位基准 `isProfileUsingDefaultStorage(profile)`：`useDefaultFlags?.globalState === true`。
    // 本仓只承载 globalStorageHome，故以"落默认全局目录"等价判定（承载差异）。
    bool isUsingDefaultStorage() const;
};

inline bool IUserDataProfile::isUsingDefaultStorage() const
{
    return globalStorageHome.endsWith(QStringLiteral("/User/globalStorage/"));
}

} // namespace nextpilot::plotscope::storage
