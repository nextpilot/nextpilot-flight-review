#pragma once

// toggleTabFocusMode.h —— 对位 VSCode `editor/contrib/toggleTabFocusMode/browser/toggleTabFocusMode.ts`
// （1.148.0，59 行）：Tab 键焦点模式全局切换。
//
// 基准出处：ToggleTabFocusModeAction（:13 Action2 'editor.action.toggleTabFocusMode'，
// Ctrl+M，:34-41 run：TabFocus.setTabFocusMode(!getTabFocusMode()) + aria 播报）。
//
// 载体差异（登记）：
//   1. 基准 Action2（全局命令，无编辑器形参）→ EditorAction 承载（run 弃用 editor 形参）。
//   2. TabFocus 状态模块 → browser/config/tabFocus.h（差异见该头注）。
//   3. aria 播报（:36-40）→ 宿主无障碍层另行承载（登记）。
//   4. f1/commandPalette 元数据（:26-31）不承载（本仓命令面板取 label 面）。

namespace nextpilot::plotscope::editor {
// （无新增公共契约：动作为本单元私有）
} // namespace nextpilot::plotscope::editor
