#pragma once

// 对位 VSCode `src/vs/base/common/ports.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件搬 `randomPort()`（ports.ts:10-13）——返回 1025~65535 之间的随机端口。
// 基准用 `min + Math.floor((max - min) * Math.random())`，此处用 QRandomGenerator 的
// 半开区间 `bounded(n)` 承载，取值域与基准一致。

#include <QRandomGenerator>

namespace nextpilot::plotscope::base {

/**
 * @returns Returns a random port between 1025 and 65535.
 */
inline int randomPort()
{
    const int min = 1025;
    const int max = 65535;
    return min + static_cast<int>(QRandomGenerator::global()->bounded(static_cast<quint32>(max - min)));
}

} // namespace nextpilot::plotscope::base
