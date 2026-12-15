#pragma once

// Qt 适配特例：VSCode 的图标着色是 CSS 完成的（`ThemeIcon` → `.codicon` 类 + CSS 变量
// `color`，见 vs/base/common/themables.ts 的 `asClassName` 与 `asCssVariable`）。Qt 没有
// CSS 变量继承链，也没有 codicon 字体，只能把 SVG 当蒙版按颜色烘焙成 QIcon。
//
// 因此本文件在基准中**没有同名对应物**，是已批准的唯一平台特例；概念仍严格沿用
// `ThemeIcon`（`base/common/themables.h`），颜色语义仍是 theme token
// （由调用方从 WorkbenchThemeService 解析后传入），不在此处定义任何颜色常量。

#include <QColor>
#include <QIcon>

#include "base/common/themables.h"

namespace nextpilot::plotscope::base {

// 把 `:/icons/<id>.svg` 渲染成按 `color` 着色的 QIcon（16/20/24/32 四档）。
// `color` 无效时返回未着色的原始图标；资源不存在返回空 QIcon（与 VSCode 缺失图标一致：
// 不抛错，调用方拿到的是"无图标"）。
QIcon renderThemeIcon(const ThemeIcon &icon, const QColor &color);

} // namespace nextpilot::plotscope::base
