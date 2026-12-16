#pragma once

// 主题图标渲染。
//
// 对位 VSCode `vs/platform/theme/browser/iconsStyleSheet.ts`：基准把 ThemeIcon 变成
// 浏览器可直接用的资源（生成 CSS 背景规则，靠 currentColor 跟随主题）。Qt 侧的等价物
// 是 QIcon，所以本文件承载"按当前主题色把 ThemeIcon 渲染成 QIcon"这条 browser-only 路径。
//
// common/themeService.h 只留 IThemeService 读回面与进程级定位器：那层不碰 GUI 类型，
// 否则 platform/common 会被 QIcon 拖进 browser 依赖。

#include "base/common/themables.h"

#include <QIcon>

namespace nextpilot::plotscope::workbench {

// 按 ThemeIcon 的 color token 取色并渲染成 QIcon：颜色来自当前主题服务，渲染走
// base/browser 的 Qt 适配特例（基准由 CSS currentColor 完成）。
// 未装配主题服务（CLI）时返回不带着色的原始图标。
QIcon renderThemeIcon(const base::ThemeIcon &icon);

} // namespace nextpilot::plotscope::workbench
