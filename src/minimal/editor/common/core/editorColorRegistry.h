// 对位基准 1.148.0 src/vs/editor/common/core/editorColorRegistry.ts（逐字移植）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

namespace nextpilot::plotscope::editor::core {

// 对位基准「模块加载即注册副作用」：基准 editorColorRegistry.ts 顶层逐条 registerColor，
// C++ 需显式调用（编辑器装配期或测试期调用一次；ColorRegistry::registerColor 幂等，
// 重复 id 以 insert 覆盖，与基准 platform/theme/common/colors/editorColors.ts 的
// 少量重叠条目不冲突）。
//
// 载体差异登记（详见 editorColorRegistry.cpp 头部）：
//   - registerThemingParticipant（IME 输入区 CSS 注入）不承载（本仓无 CSS 层）。
//   - registerColor 第 5 参 deprecatedMessage 裁剪（本仓无 JSON 设置编辑器消费者）。

void registerEditorCoreColors();

} // namespace nextpilot::plotscope::editor::core
