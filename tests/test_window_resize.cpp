// IL2LR5 验收：无边框窗口四边/四角 resize 命中纯函数（对位 Win32 WM_NCHITTEST 与
// PR497 的 GetWindowRect 屏幕坐标口径）。纯几何测试，不依赖真窗口/屏幕/DPI，
// 在 offscreen 下稳定复现"上下边能否命中"——这正是之前只测按钮 geometry 漏掉的部分。
//
// 坐标约定：screenPos 与 windowRect 同为屏幕物理坐标；windowRect 用 Win32 RECT
// 语义构造（QRect(left, top, right-left, bottom-top)，即 right/bottom 为外缘+1）。

#include "workbench/browser/windowResizeHitTest.h"

#include "doctest_compat.h"

using namespace nextpilot::plotscope::workbench;

namespace {
// 窗口外缘：屏幕坐标 [0,1024) x [0,728)，对应 GetWindowRect{0,0,1024,728}。
const QRect kWindow(0, 0, 1024, 728);
const int kBorder = 8;
} // namespace

TEST_CASE("windowResize.hitTest: 上下左右四边中点命中对应边（IL2LR5 核心：上下边可拖）")
{
    // 顶边中点：y < top+border(8)、x 居中 → Top。
    CHECK(hitTestResizeBorder(QPoint(512, 4), kWindow, kBorder, false) == ResizeEdge::Top);
    // 底边中点：bottom=728，y >= 728-8=720 → Bottom。
    CHECK(hitTestResizeBorder(QPoint(512, 723), kWindow, kBorder, false) == ResizeEdge::Bottom);
    // 左右边中点。
    CHECK(hitTestResizeBorder(QPoint(4, 364), kWindow, kBorder, false) == ResizeEdge::Left);
    CHECK(hitTestResizeBorder(QPoint(1019, 364), kWindow, kBorder, false) == ResizeEdge::Right);
}

TEST_CASE("windowResize.hitTest: 四角优先于四边")
{
    CHECK(hitTestResizeBorder(QPoint(4, 4), kWindow, kBorder, false) == ResizeEdge::TopLeft);
    CHECK(hitTestResizeBorder(QPoint(1019, 4), kWindow, kBorder, false) == ResizeEdge::TopRight);
    CHECK(hitTestResizeBorder(QPoint(4, 723), kWindow, kBorder, false) == ResizeEdge::BottomLeft);
    CHECK(hitTestResizeBorder(QPoint(1019, 723), kWindow, kBorder, false) == ResizeEdge::BottomRight);
}

TEST_CASE("windowResize.hitTest: 窗口中央不命中（保留标题栏拖拽/正常鼠标事件）")
{
    CHECK(hitTestResizeBorder(QPoint(512, 364), kWindow, kBorder, false) == ResizeEdge::None);
    // 离顶边刚好超出命中带一个像素（border=8 → y=8）不应命中。
    CHECK(hitTestResizeBorder(QPoint(512, 8), kWindow, kBorder, false) == ResizeEdge::None);
}

TEST_CASE("windowResize.hitTest: 命中带边界口径（< left+border / >= right-border）")
{
    // y = top + border - 1 = 7，命中带内 → Top；y=8 已在带外（上一条测过）。
    CHECK(hitTestResizeBorder(QPoint(512, 7), kWindow, kBorder, false) == ResizeEdge::Top);
    // x = right - border = 1016，命中带内 → Right；x=1015 在带外。
    CHECK(hitTestResizeBorder(QPoint(1016, 364), kWindow, kBorder, false) == ResizeEdge::Right);
    CHECK(hitTestResizeBorder(QPoint(1015, 364), kWindow, kBorder, false) == ResizeEdge::None);
}

TEST_CASE("windowResize.hitTest: 最大化/全屏恒不命中（系统 resize 手柄在屏外）")
{
    CHECK(hitTestResizeBorder(QPoint(512, 4), kWindow, kBorder, true) == ResizeEdge::None);
    CHECK(hitTestResizeBorder(QPoint(4, 4), kWindow, kBorder, true) == ResizeEdge::None);
    CHECK(hitTestResizeBorder(QPoint(1019, 723), kWindow, kBorder, true) == ResizeEdge::None);
}

TEST_CASE("windowResize.hitTest: 边框宽度为 0/负 → 不命中")
{
    CHECK(hitTestResizeBorder(QPoint(4, 4), kWindow, 0, false) == ResizeEdge::None);
    CHECK(hitTestResizeBorder(QPoint(4, 4), kWindow, -1, false) == ResizeEdge::None);
}

TEST_CASE("windowResize.hitTest: 偏移窗口（非 0 原点）+ 不同 DPI 边框宽度口径都正确")
{
    // 窗口在屏幕 (100,50)~(1124,778)，验证用的是屏幕绝对坐标而非本地相对。
    const QRect offsetWin(100, 50, 1024, 728);
    CHECK(hitTestResizeBorder(QPoint(100 + 512, 50 + 4), offsetWin, kBorder, false) == ResizeEdge::Top);
    CHECK(hitTestResizeBorder(QPoint(100 + 4, 50 + 364), offsetWin, kBorder, false) == ResizeEdge::Left);
    CHECK(hitTestResizeBorder(QPoint(100 + 512, 50 + 364), offsetWin, kBorder, false) == ResizeEdge::None);
    // 高 DPI 下边框逻辑宽更大（如 12）：边缘仍命中，中心仍不命中。
    const int wideBorder = 12;
    CHECK(hitTestResizeBorder(QPoint(512, 10), kWindow, wideBorder, false) == ResizeEdge::Top);
    CHECK(hitTestResizeBorder(QPoint(512, 364), kWindow, wideBorder, false) == ResizeEdge::None);
    // 极窄窗口：左右命中带重叠时，靠左的点判 Left（不崩、不误判成 Right）。
    const QRect narrow(0, 0, 10, 100);
    CHECK(hitTestResizeBorder(QPoint(2, 50), narrow, 8, false) == ResizeEdge::Left);
}
