#pragma once

// 对位 VSCode `src/vs/base/common/desktopEnvironmentInfo.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `DesktopEnvironment` 枚举、两个环境变量名常量与 `getDesktopEnvironment()`（:41）。
//
// 语言映射：
//   - 字符串枚举（`UNKNOWN = 'UNKNOWN'` …）→ `enum class`：成员名与基准一致，字面量值只是显示名，
//     判定全按成员进行，故不承载字符串值。
//   - `env['X']` → process.h 的 `env()` 表查询；`'X' in env` → 表里是否有该键（`contains`）。
//   - `env['X'] ? ... : ...` 的空串语义：基准把空串当假值，这里按“键存在且非空”承载。

#include "base/common/process.h"

#include <QString>
#include <QStringList>

#include <map>
#include <optional>

namespace nextpilot::plotscope::base {

// process.ts 的 env 承载在 foundation::process（process.h），此处按基准的 env['X'] 用法取用。
namespace process = foundation::process;

// 对位 desktopEnvironmentInfo.ts:10 DesktopEnvironment。
enum class DesktopEnvironment
{
    UNKNOWN,
    CINNAMON,
    DEEPIN,
    GNOME,
    KDE3,
    KDE4,
    KDE5,
    KDE6,
    PANTHEON,
    UNITY,
    XFCE,
    UKUI,
    LXQT,
};

// 对位 desktopEnvironmentInfo.ts:26 kXdgCurrentDesktopEnvVar。
inline const QString kXdgCurrentDesktopEnvVar = QStringLiteral("XDG_CURRENT_DESKTOP");
// 对位 desktopEnvironmentInfo.ts:27 kKDESessionEnvVar。
inline const QString kKDESessionEnvVar = QStringLiteral("KDE_SESSION_VERSION");

namespace {

// env['X']：基准下标访问返回 string | undefined。
std::optional<QString> envValue(const std::map<QString, QString> &environment, const QString &key)
{
    const auto found = environment.find(key);
    if (found == environment.end())
    {
        return std::nullopt;
    }
    return found->second;
}

// `'X' in env`。
bool envHas(const std::map<QString, QString> &environment, const QString &key)
{
    return environment.find(key) != environment.end();
}

} // namespace

// 对位 desktopEnvironmentInfo.ts:28 getDesktopEnvironment()。
inline DesktopEnvironment getDesktopEnvironment()
{
    const auto &environment = process::env();

    const auto xdgCurrentDesktop = envValue(environment, kXdgCurrentDesktopEnvVar);
    if (xdgCurrentDesktop && !xdgCurrentDesktop->isEmpty())
    {
        QStringList values;
        for (const QString &value : xdgCurrentDesktop->split(QLatin1Char(':')))
        {
            const QString trimmed = value.trimmed();
            if (!trimmed.isEmpty())
            {
                values.append(trimmed);
            }
        }
        for (const QString &value : values)
        {
            if (value == QStringLiteral("Unity"))
            {
                const auto desktopSessionUnity = envValue(environment, QStringLiteral("DESKTOP_SESSION"));
                if (desktopSessionUnity && desktopSessionUnity->contains(QStringLiteral("gnome-fallback")))
                {
                    return DesktopEnvironment::GNOME;
                }
                return DesktopEnvironment::UNITY;
            }
            if (value == QStringLiteral("Deepin"))
            {
                return DesktopEnvironment::DEEPIN;
            }
            if (value == QStringLiteral("GNOME"))
            {
                return DesktopEnvironment::GNOME;
            }
            if (value == QStringLiteral("X-Cinnamon"))
            {
                return DesktopEnvironment::CINNAMON;
            }
            if (value == QStringLiteral("KDE"))
            {
                const auto kdeSession = envValue(environment, kKDESessionEnvVar);
                if (kdeSession && *kdeSession == QStringLiteral("5"))
                {
                    return DesktopEnvironment::KDE5;
                }
                if (kdeSession && *kdeSession == QStringLiteral("6"))
                {
                    return DesktopEnvironment::KDE6;
                }
                return DesktopEnvironment::KDE4;
            }
            if (value == QStringLiteral("Pantheon"))
            {
                return DesktopEnvironment::PANTHEON;
            }
            if (value == QStringLiteral("XFCE"))
            {
                return DesktopEnvironment::XFCE;
            }
            if (value == QStringLiteral("UKUI"))
            {
                return DesktopEnvironment::UKUI;
            }
            if (value == QStringLiteral("LXQt"))
            {
                return DesktopEnvironment::LXQT;
            }
        }
    }

    const auto desktopSession = envValue(environment, QStringLiteral("DESKTOP_SESSION"));
    if (desktopSession && !desktopSession->isEmpty())
    {
        if (*desktopSession == QStringLiteral("deepin"))
        {
            return DesktopEnvironment::DEEPIN;
        }
        if (*desktopSession == QStringLiteral("gnome") || *desktopSession == QStringLiteral("mate"))
        {
            return DesktopEnvironment::GNOME;
        }
        if (*desktopSession == QStringLiteral("kde4") || *desktopSession == QStringLiteral("kde-plasma"))
        {
            return DesktopEnvironment::KDE4;
        }
        if (*desktopSession == QStringLiteral("kde"))
        {
            if (envHas(environment, kKDESessionEnvVar))
            {
                return DesktopEnvironment::KDE4;
            }
            return DesktopEnvironment::KDE3;
        }
        if (*desktopSession == QStringLiteral("xfce") || *desktopSession == QStringLiteral("xubuntu"))
        {
            return DesktopEnvironment::XFCE;
        }
        if (*desktopSession == QStringLiteral("ukui"))
        {
            return DesktopEnvironment::UKUI;
        }
    }

    if (envHas(environment, QStringLiteral("GNOME_DESKTOP_SESSION_ID")))
    {
        return DesktopEnvironment::GNOME;
    }
    if (envHas(environment, QStringLiteral("KDE_FULL_SESSION")))
    {
        if (envHas(environment, kKDESessionEnvVar))
        {
            return DesktopEnvironment::KDE4;
        }
        return DesktopEnvironment::KDE3;
    }

    return DesktopEnvironment::UNKNOWN;
}

} // namespace nextpilot::plotscope::base
