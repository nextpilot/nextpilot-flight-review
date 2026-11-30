#pragma once

// 视图容器位置（VSCode 对位 `ViewContainerLocation`，
// `src/vs/workbench/common/views.ts`）。
//
// 只有三个位置：`Sidebar`（主侧栏）/ `Panel`（底部面板组）/ `AuxiliaryBar`（辅助栏）。
//
// 刻意不含另外两处"看起来像区域"的东西——VSCode 也没把它们放进这个枚举：
//   - 活动栏（Activity Bar）：由 `ActivitybarPart` 的活动项（`IActivity`）承载，
//     活动项指向某个 view container；活动栏本身不是容器位置，
//     其位置另有 `ActivityBarPosition`（Default/Top/Bottom/Hidden）。
//   - 中央编辑区：属 `EditorPart` 与其 editor group，不是视图容器位置。
//
// 用途：视图容器归属与停靠查询。是工作台的**代码常量**，不是方位字符串；
// `viewContainerLocationName()` / `toViewContainerLocation()` 只在 JSON / IPC /
// 旧持久化边界做一次解析与序列化，模块与注册表之间不传字符串。

#include <QString>

namespace nextpilot::plotscope::workbench {

enum class ViewContainerLocation
{
    Sidebar,      // 主侧栏（左栏，视图 section 栈）
    Panel,        // 底部面板组（输出 / 问题 / 终端 / 诊断 …）
    AuxiliaryBar, // 辅助栏（右栏，属性等并列视图）
};

// 规范名（序列化用）：`sidebar` / `panel` / `auxiliaryBar`。
QString viewContainerLocationName(ViewContainerLocation location);

// 边界解析：接受规范名，以及下表列出的一次性 alias（旧方位名与旧枚举名）。
//
// alias 是**一次性迁移映射**，不是长期双轨：新代码一律写枚举；只有读旧持久化、
// JSON 脚本、IPC 报文时才经过这里。
//
//   dock.left        → Sidebar
//   dock.right       → AuxiliaryBar
//   dock.bottom      → Panel
//   dock.diagnostics → Panel（诊断并入底部面板组，不单独占区）
//   primarySidebar   → Sidebar（旧枚举名）
//   secondarySidebar → AuxiliaryBar（旧枚举名）
//   bottom           → Panel（旧 area 词）
//   auxiliary        → AuxiliaryBar（旧 area 词）
//   canvas.center / canvas.tool → 已退役（编辑区不是视图容器位置），兜底 Sidebar
//   activitybar / editor → 已退役（见文件头），兜底 Sidebar
ViewContainerLocation toViewContainerLocation(const QString &name);

} // namespace nextpilot::plotscope::workbench
