#pragma once

#include <QPoint>
#include <QRect>

namespace nextpilot::plotscope::workbench {

// 窗口可调整尺寸的命中边：去掉 Win32 HT* 的平台耦合，只表达几何命中结果，
// 便于跨平台单测。语义与 Win32 WM_NCHITTEST 的 HTTOP/HTBOTTOM/HTLEFT/HTRIGHT
// 及四角，以及 SARibbon framelesshelper 的 edge 判定一一对应。
enum class ResizeEdge
{
    None,
    Top,
    Bottom,
    Left,
    Right,
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight,
};

// 纯几何命中判定：给定鼠标的**屏幕坐标**、窗口**外缘矩形**（同为屏幕坐标，
// 即 Win32 GetWindowRect 的语义）、四边命中带宽（像素）、是否最大化/全屏，
// 返回应触发的 resize 边。
//
// 为什么用屏幕坐标 + 窗口外缘（而非 client 坐标 + QWidget::rect()）：
//   开 WS_THICKFRAME 后，SARibbon 的 WM_NCCALCSIZE 只恢复 top，左右下三边的
//   客户区是缩进的（不含 resize 边框）。若用 ScreenToClient + rect()，真正的
//   resize 手柄落在客户区之外会被漏判，而客户区内缘反被错认成手柄、干扰 dock
//   边缘的正常点击。窗口外缘（GetWindowRect）才与 WM_NCHITTEST 的 lParam 屏幕
//   坐标同域、且精确覆盖 resize 手柄区——这是 QWK/Windows frameless 的标准口径。
//
// windowRect 用 Qt QRect 闭区间语义构造：QRect(left, top, wr.right-wr.left, ...)，
// 其 right()/bottom() 是最右/最下那个像素（= Win32 RECT 的 right/bottom - 1）。
// 命中带（等价于 PR497 的 x >= wr.right-border，左右/上下各 border 个像素）：
//   left:  x <  windowRect.left + border；right:  x >  windowRect.right  - border；
//   top:   y <  windowRect.top + border； bottom: y >  windowRect.bottom - border。
// 四角优先于四边；最大化/全屏恒返回 None（此时系统 resize 手柄在屏外、不可 resize）。
inline ResizeEdge hitTestResizeBorder(const QPoint &screenPos, const QRect &windowRect, int borderWidth,
                                      bool maximizedOrFullscreen)
{
    if (maximizedOrFullscreen || borderWidth <= 0 || !windowRect.isValid())
        return ResizeEdge::None;

    const bool onLeft = screenPos.x() < windowRect.left() + borderWidth;
    const bool onRight = screenPos.x() > windowRect.right() - borderWidth;
    const bool onTop = screenPos.y() < windowRect.top() + borderWidth;
    const bool onBottom = screenPos.y() > windowRect.bottom() - borderWidth;

    if (onTop && onLeft)
        return ResizeEdge::TopLeft;
    if (onTop && onRight)
        return ResizeEdge::TopRight;
    if (onBottom && onLeft)
        return ResizeEdge::BottomLeft;
    if (onBottom && onRight)
        return ResizeEdge::BottomRight;
    if (onLeft)
        return ResizeEdge::Left;
    if (onRight)
        return ResizeEdge::Right;
    if (onTop)
        return ResizeEdge::Top;
    if (onBottom)
        return ResizeEdge::Bottom;
    return ResizeEdge::None;
}

} // namespace nextpilot::plotscope::workbench
