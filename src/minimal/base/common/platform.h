// 对位基准 1.148.0 src/vs/base/common/platform.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <QString>

namespace nextpilot::plotscope::foundation {
namespace platform {

// 对位 platform.ts:121 Platform。
enum class Platform
{
    Web,
    Mac,
    Linux,
    Windows
};

// 对位 platform.ts:127 PlatformName。
using PlatformName = QString;

// 对位 platform.ts:129 PlatformToString。
inline PlatformName PlatformToString(Platform platform)
{
    switch (platform)
    {
        case Platform::Web: return QStringLiteral("Web");
        case Platform::Mac: return QStringLiteral("Mac");
        case Platform::Linux: return QStringLiteral("Linux");
        case Platform::Windows: return QStringLiteral("Windows");
    }
    return {};
}

// 对位 platform.ts:147-158 平台判定常量。基准在运行时按 node 进程判定；
// C++ 以编译期目标平台判定，语义等价（同一份代码只为本平台构建）。
#if defined(_WIN32)
inline constexpr bool isWindows = true;
inline constexpr bool isMacintosh = false;
inline constexpr bool isLinux = false;
#elif defined(__APPLE__)
inline constexpr bool isWindows = false;
inline constexpr bool isMacintosh = true;
inline constexpr bool isLinux = false;
#else
inline constexpr bool isWindows = false;
inline constexpr bool isMacintosh = false;
inline constexpr bool isLinux = true;
#endif

inline constexpr bool isLinuxSnap = false;
inline constexpr bool isChromeOS = false;
inline constexpr bool isNative = true;
inline constexpr bool isElectron = false;
inline constexpr bool isWeb = false;
inline constexpr bool isWebWorker = false;
inline constexpr bool isIOS = false;
inline constexpr bool isMobile = false;
inline constexpr bool isCI = false;

// 对位 platform.ts:164 platform。
inline constexpr Platform platform = isMacintosh ? Platform::Mac : (isWindows ? Platform::Windows : Platform::Linux);

// 对位 platform.ts:261 OperatingSystem。
enum class OperatingSystem
{
    Windows = 1,
    Macintosh = 2,
    Linux = 3
};

// 对位 platform.ts:266 OS。
inline constexpr OperatingSystem OS =
    (isMacintosh || isIOS ? OperatingSystem::Macintosh
                          : (isWindows ? OperatingSystem::Windows : OperatingSystem::Linux));

} // namespace platform
} // namespace nextpilot::plotscope::foundation
