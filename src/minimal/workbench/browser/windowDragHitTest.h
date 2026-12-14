// Linux 标题栏拖拽区命中判定（纯函数，供单测）。
//
// 背景（拖拽贴边分屏）：Linux 上 WM 的拖到屏幕边缘出半屏预览（Mutter/KWin 的
// tiling），只对"WM 接管的拖动"生效。SAFramelessHelper 的模拟拖拽用
// QWidget::move() 让窗口跟手，WM 不知道窗口在被拖动，贴边分屏永远不触发。
// 所以标题栏左键按下时要走 QWindow::startSystemMove() 把拖动还给 WM。
//
// 本函数判定"按下点是否属于标题栏可拖区"，口径对位 saribbon Windows 路径
// nativeEvent 的 HTCAPTION 判定（SARibbonMainWindow.cpp SA::isTitleBarDragArea）：
//   - 只看窗口顶部 titleHeight 高的标题带；
//   - 排除带内可交互控件（系统按钮组、快速访问栏、tab 栏、应用按钮、标题图标），
//     它们要保持正常接收鼠标事件；
//   - 全屏时命中失败（WM 拖全屏窗口无意义）；
//   - 最大化时允许命中：系统拖动最大化窗口（拖拽还原）是 GNOME/KWin 的标准行为，
//     与 Windows 版"最大化不返回 HTCAPTION"刻意不同——Linux 版把语义交给 WM。
//
// 不放进 3rdparty（vendored SARibbon 不动）；与 windowResizeHitTest.h 同域、
// 同为可单测纯函数。

#pragma once

#include <QList>
#include <QPoint>
#include <QRect>

namespace nextpilot::plotscope::workbench {

// localPos：主窗口本地逻辑坐标；windowRect：主窗口 rect()；
// titleHeight：标题带高（ribbonBar()->titleBarHeight()，<=0 直接不命中）；
// excludedRects：窗口本地坐标的可交互控件矩形；fullScreen：窗口是否全屏。
inline bool hitTitleBarDragRegion(const QPoint &localPos, const QRect &windowRect, int titleHeight,
                                  const QList<QRect> &excludedRects, bool fullScreen)
{
    if (fullScreen || titleHeight <= 0 || !windowRect.contains(localPos))
        return false;
    const QRect titleBarRect(windowRect.left(), windowRect.top(), windowRect.width(), titleHeight);
    if (!titleBarRect.contains(localPos))
        return false;
    for (const QRect &r : excludedRects)
    {
        if (r.isValid() && r.contains(localPos))
            return false;
    }
    return true;
}

} // namespace nextpilot::plotscope::workbench
