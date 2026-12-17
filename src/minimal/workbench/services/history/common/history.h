#pragma once

// 对位 VSCode `vs/workbench/services/history/common/history.ts`（1.148.0）的枚举契约：
// GoFilter（:19）/ GoScope（:44）。导航栈实现（browser/historyService.ts）在 browser 侧。
//
// 能力缺失如实标注：本仓导航栈只按 GoScope 分栈，尚未按 GoFilter（None/Edits/Navigation）
// 记录并过滤导航来源；goForward/goBack/goPrevious/goLast 的 filter 形参当前未参与筛选。
// 按铁律记为未实现，不虚标为已对齐；后续按来源分栈需单独实现。

namespace nextpilot::plotscope::workbench {

// 对位基准 history.ts:19 GoFilter（导航来源过滤；枚举值 0/1/2 逐字对齐）。
enum class GoFilter
{
    None = 0,
    Edits,
    Navigation
};

// 对位基准 history.ts:44 GoScope（导航作用域；枚举值 0/1/2 逐字对齐）。
enum class GoScope
{
    Default = 0,
    EditorGroup,
    Editor
};

} // namespace nextpilot::plotscope::workbench
