// Linux 拖拽贴边分屏：标题栏可拖区命中判定纯函数（parts/titlebar/titlebarPart.h）。
// 口径对位 saribbon Windows nativeEvent 的 HTCAPTION 判定，差异：
//   - 最大化允许命中（系统拖动最大化窗口 = 拖拽还原，WM 标准行为）；
//   - 全屏不命中。
// 交互控件（系统按钮组/快速访问栏/tab 栏/应用按钮/标题图标）排除在外。

#include "workbench/browser/parts/titlebar/titlebarPart.h"

#include "doctest_compat.h"

#include <optional>

using nextpilot::plotscope::workbench::hitTitleBarDragRegion;

namespace {
const QRect kWindowRect(0, 0, 1280, 800);
constexpr int kTitleHeight = 30;
const QList<QRect> kNoExcluded = {};
} // namespace

TEST_CASE("windowDrag: 标题带内命中、带外不命中")
{
    CHECK(hitTitleBarDragRegion(QPoint(600, 15), kWindowRect, kTitleHeight, kNoExcluded, false));
    CHECK_FALSE(hitTitleBarDragRegion(QPoint(600, 40), kWindowRect, kTitleHeight, kNoExcluded, false));
    CHECK_FALSE(hitTitleBarDragRegion(QPoint(600, -1), kWindowRect, kTitleHeight, kNoExcluded, false));
}

TEST_CASE("windowDrag: 排除交互控件矩形")
{
    const QList<QRect> excluded = {QRect(1000, 0, 280, 26)}; // 系统按钮组
    CHECK(hitTitleBarDragRegion(QPoint(600, 15), kWindowRect, kTitleHeight, excluded, false));
    CHECK_FALSE(hitTitleBarDragRegion(QPoint(1100, 10), kWindowRect, kTitleHeight, excluded, false));
    // 控件矩形失效（隐藏控件）不应影响命中
    CHECK(hitTitleBarDragRegion(QPoint(1100, 10), kWindowRect, kTitleHeight, {QRect()}, false));
}

TEST_CASE("windowDrag: titleHeight<=0 不命中（titleBarHeight=0 拖拽失效口径）")
{
    CHECK_FALSE(hitTitleBarDragRegion(QPoint(600, 5), kWindowRect, 0, kNoExcluded, false));
}

TEST_CASE("windowDrag: 全屏不命中、最大化仍命中（交给 WM 拖拽还原）")
{
    CHECK_FALSE(hitTitleBarDragRegion(QPoint(600, 15), kWindowRect, kTitleHeight, kNoExcluded, true));
    CHECK(hitTitleBarDragRegion(QPoint(600, 15), kWindowRect, kTitleHeight, kNoExcluded, false));
}

TEST_CASE("windowDrag: 窗口矩形外不命中")
{
    CHECK_FALSE(hitTitleBarDragRegion(QPoint(1300, 15), kWindowRect, kTitleHeight, kNoExcluded, false));
}
