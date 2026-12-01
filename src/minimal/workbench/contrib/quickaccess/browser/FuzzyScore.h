#pragma once

#include <QString>

namespace nextpilot::plotscope::workbench {

// 命令面板模糊打分（对位 VSCode `fuzzyScore`）：一维扫描，不建二维 DP 表。
// 命中奖励：连续命中、词边界（分隔符后）、camelCase 大写、query 首字符命中 target 首字符；
// 跳过的字符按 gap 长度惩罚。返回 -1 表示 query 不是 target 的子序列（不匹配）。
int scoreFuzzy(const QString &query, const QString &target);

} // namespace nextpilot::plotscope::workbench
