#pragma once

// 对位 VSCode `vs/workbench/common/theme.ts`：工作台语义色注册面。
//
// 基准该文件顶层 `export const X = registerColor(...)`，模块加载即把 workbench 色
// （tab.border / panel.border / sideBar.background …）注册进 platform 的 ColorRegistry；
// platform/theme 只提供 registerColor 机制与 platform 色表，不认识 workbench 色。
// C++ 承载：注册动作收在 registerWorkbenchColors()（实现见同目录 theme.cpp），
// 由 workbench 层装配点（WorkbenchThemeService 构造）显式调用一次，对位模块加载即注册。

namespace nextpilot::plotscope::theme::colors {

// 注册工作台语义色（对位 theme.ts 顶层的 registerColor 调用集合）。幂等，装配期调用一次。
void registerWorkbenchColors();

} // namespace nextpilot::plotscope::theme::colors
