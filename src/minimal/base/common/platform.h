// 对位基准 1.148.0 src/vs/base/common/platform.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <QString>
#include <QTimer>

#include <cstdint>
#include <functional>
#include <map>
#include <optional>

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

// 对位 platform.ts:8 LANGUAGE_DEFAULT。
inline const QString LANGUAGE_DEFAULT = QStringLiteral("en");

// 对位 platform.ts:28 IProcessEnvironment：环境变量表（键值为字符串）。
using IProcessEnvironment = std::map<QString, QString>;

// 对位 platform.ts:39 INodeProcess：只保留 platform 判定所需的字段面。
struct INodeProcess
{
    QString platform;
    QString arch;
    IProcessEnvironment env;
    std::optional<QString> type;
    std::function<QString()> cwd;
};

// 对位 platform.ts:156 webWorkerOrigin：web worker 下才有源，原生环境不存在。
inline const std::optional<QString> &webWorkerOrigin()
{
    static const std::optional<QString> origin = std::nullopt;
    return origin;
}

// 对位 platform.ts:165 userAgent：浏览器 UA，原生环境不存在。
inline const std::optional<QString> &userAgent()
{
    static const std::optional<QString> agent = std::nullopt;
    return agent;
}

// 对位 platform.ts:172 language：界面语言，形如全部小写的 `zh-tw` / `de`。
// 基准在原生环境下取自 VSCODE_NLS_CONFIG 的 resolvedLanguage，缺省回落 LANGUAGE_DEFAULT；
// 本仓尚未接入 NLS 配置服务，取缺省值。
inline const QString &language() { return LANGUAGE_DEFAULT; }

// 对位 platform.ts:174 namespace Language。
namespace Language {

inline QString value() { return language(); }

// 对位 platform.ts:180 isDefaultVariant()。
inline bool isDefaultVariant()
{
    const QString current = language();
    if (current.size() == 2)
        return current == QStringLiteral("en");
    if (current.size() >= 3)
        return current.at(0) == QLatin1Char('e') && current.at(1) == QLatin1Char('n') &&
               current.at(2) == QLatin1Char('-');
    return false;
}

// 对位 platform.ts:190 isDefault()。
inline bool isDefault() { return language() == QStringLiteral("en"); }

} // namespace Language

// 对位 platform.ts:201 locale / :207 platformLocale / :213 regionalLocale。
// 基准在原生环境下取自 VSCODE_NLS_CONFIG 的 userLocale / osLocale / regionalLocale，
// 缺省为 LANGUAGE_DEFAULT；本仓尚未接入 NLS 配置服务，取缺省值。
inline const QString &locale() { return LANGUAGE_DEFAULT; }
inline const QString &platformLocale() { return LANGUAGE_DEFAULT; }
inline const QString &regionalLocale() { return LANGUAGE_DEFAULT; }

// 对位 platform.ts:218 translationsConfigFile：语言包配置路径，未接入语言包时不存在。
inline const std::optional<QString> &translationsConfigFile()
{
    static const std::optional<QString> configFile = std::nullopt;
    return configFile;
}

// 对位 platform.ts:220 setTimeout0IsFaster：仅浏览器 postMessage 路径更快，原生环境为 false。
inline constexpr bool setTimeout0IsFaster = false;

// 对位 platform.ts:228 setTimeout0：等价于 setTimeout(0)。
inline void setTimeout0(const std::function<void()> &callback) { QTimer::singleShot(0, callback); }

// 对位 platform.ts:270 isLittleEndian()：按宿主字节序判定。
inline bool isLittleEndian()
{
    const uint16_t test = 0x0201;
    const uint8_t firstByte = reinterpret_cast<const uint8_t *>(&test)[0];
    return firstByte == 0x01;
}

// 对位 platform.ts:282-287 浏览器判定：基准在原生环境下 UA 为空，全部为 false。
// 本仓为原生桌面宿主，同一组判定按 UA 分支的结论承载。
inline constexpr bool isChrome = false;
inline constexpr bool isFirefox = false;
inline constexpr bool isSafari = false;
inline constexpr bool isEdge = false;
inline constexpr bool isAndroid = false;
inline constexpr bool hasElectronUserAgent = false;

// 对位 platform.ts:289 isTahoeOrNewer(osVersion)。
inline bool isTahoeOrNewer(const QString &osVersion) { return osVersion.toDouble() >= 25; }

} // namespace platform
} // namespace nextpilot::plotscope::foundation
