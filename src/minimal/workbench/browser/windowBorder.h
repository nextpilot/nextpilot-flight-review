#pragma once

#include <QColor>
#include <optional>

namespace nextpilot::plotscope::workbench {

// 窗口 1px 外沿描边的取色判定（[B4c] 浅色主题下无边框窗口与周围白背景无边界）。
//
// 基准对位 VSCode 1.148 layout.ts:795-820 的 updateWindowBorder：
//   - fullscreen 永不画；
//   - 激活窗口用 window.activeBorder、失焦用 window.inactiveBorder；
//   - "If the inactive color is missing, fallback to the active one"；
//   - 两 token 都缺省 → 无边框（基准 light/dark 默认 null 的行为）。
//
// 为什么本仓需要补默认色（基准默认 null 我们不能照抄）：基准的 null 前提是
// Windows/macOS 上有 DWM/原生窗口描边兜底；本仓 Workbench 是 Qt frameless
// （SARibbon UseRibbonFrame，无 DWM 等效层），浅色主题下整窗白色与桌面背景
// 融合，窗口范围分辨不出。token 默认值在 miscColors 补 #c8c8c8/#444444。
//
// 返回 std::nullopt 表示不画边框。
inline std::optional<QColor> windowBorderColor(bool fullscreen, bool windowActive, const QColor &activeBorder,
                                               const QColor &inactiveBorder)
{
    if (fullscreen)
        return std::nullopt;
    if (windowActive)
        return activeBorder.isValid() ? std::optional<QColor>(activeBorder) : std::nullopt;
    if (inactiveBorder.isValid())
        return inactiveBorder;
    return activeBorder.isValid() ? std::optional<QColor>(activeBorder) : std::nullopt;
}

} // namespace nextpilot::plotscope::workbench
