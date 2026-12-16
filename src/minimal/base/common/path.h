// 对位基准 1.148.0 src/vs/base/common/path.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/platform.h"

#include <QString>

namespace nextpilot::plotscope::foundation {
namespace path {

// 对位 path.ts:1588 sep：平台路径分隔符。
inline const QString sep = platform::isWindows ? QStringLiteral("\\") : QStringLiteral("/");

// 对位 path.ts:1589 delimiter：平台路径列表分隔符。
inline const QString delimiter = platform::isWindows ? QStringLiteral(";") : QStringLiteral(":");

} // namespace path
} // namespace nextpilot::plotscope::foundation
