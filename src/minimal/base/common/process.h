// 对位基准 1.148.0 src/vs/base/common/process.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/platform.h"

#include <QDir>
#include <QProcessEnvironment>
#include <QString>
#include <QSysInfo>

#include <map>

namespace nextpilot::plotscope::foundation {
namespace process {

// 对位 process.ts:55 cwd：node 下优先取 VSCODE_CWD，再取进程工作目录。
inline QString cwd()
{
    const QString vscodeCwd = qEnvironmentVariable("VSCODE_CWD");
    if (!vscodeCwd.isEmpty())
        return vscodeCwd;

    return QDir::currentPath();
}

// 对位 process.ts:63 env：进程环境变量的只读快照。
inline const std::map<QString, QString> &env()
{
    static const std::map<QString, QString> snapshot = [] {
        std::map<QString, QString> result;
        const QStringList entries = QProcessEnvironment::systemEnvironment().toStringList();
        for (const QString &entry : entries)
        {
            const int separator = entry.indexOf(QLatin1Char('='));
            if (separator > 0)
                result[entry.left(separator)] = entry.mid(separator + 1);
        }
        return result;
    }();
    return snapshot;
}

// 对位 process.ts:69 platform：node 进程平台名（'win32' / 'darwin' / 'linux'）。
// 与 platform.h 的 platform（Platform 枚举）同名不同语义，按命名空间区分。
inline QString platform()
{
    if (nextpilot::plotscope::foundation::platform::isWindows)
        return QStringLiteral("win32");
    if (nextpilot::plotscope::foundation::platform::isMacintosh)
        return QStringLiteral("darwin");
    return QStringLiteral("linux");
}

// 对位 process.ts:76 arch：宿主 CPU 架构。
// 基准在 web 下为 undefined、node 下为 process.arch（'x64' / 'arm64' 等）；
// 本仓只为本平台构建，返回值取自 QSysInfo，架构拼写沿用 Qt 口径，不宣称与 node 拼写一致。
inline QString arch() { return QSysInfo::currentCpuArchitecture(); }

} // namespace process
} // namespace nextpilot::plotscope::foundation
