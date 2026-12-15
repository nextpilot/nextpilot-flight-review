// [B4c] 窗口 1px 外沿描边取色纯函数（workbench/browser/layout.h，对位 layout.ts）。
// 对位 VSCode 1.148 layout.ts:795-820 updateWindowBorder 的判定：
//   - fullscreen 永不画（基准 windowBorder=false 分支）；
//   - 激活窗口用 activeBorder，失焦用 inactiveBorder；
//   - "If the inactive color is missing, fallback to the active one"；
//   - 两 token 都缺省（基准 light/dark 默认 null）→ 不画。
// 纯函数测试，不依赖真窗口/主题服务，offscreen 下稳定。

#include "workbench/browser/layout.h"

#include <optional>

#include "doctest_compat.h"

using nextpilot::plotscope::workbench::windowBorderColor;

namespace {
const QColor kActive(0xc8, 0xc8, 0xc8);
const QColor kInactive(0x44, 0x44, 0x44);
const QColor kNone; // 无效色 = 基准 null
} // namespace

TEST_CASE("windowBorder: fullscreen 永不画")
{
    CHECK_FALSE(windowBorderColor(true, true, kActive, kInactive).has_value());
    CHECK_FALSE(windowBorderColor(true, false, kActive, kInactive).has_value());
}

TEST_CASE("windowBorder: 激活用 activeBorder")
{
    const auto c = windowBorderColor(false, true, kActive, kInactive);
    REQUIRE(c.has_value());
    CHECK(c == std::optional<QColor>(kActive));
}

TEST_CASE("windowBorder: 失焦用 inactiveBorder")
{
    const auto c = windowBorderColor(false, false, kActive, kInactive);
    REQUIRE(c.has_value());
    CHECK(c == std::optional<QColor>(kInactive));
}

TEST_CASE("windowBorder: inactive 缺省回退 active（基准 fallback 注释）")
{
    const auto c = windowBorderColor(false, false, kActive, kNone);
    REQUIRE(c.has_value());
    CHECK(c == std::optional<QColor>(kActive));
}

TEST_CASE("windowBorder: 两 token 都缺省不画（基准 light/dark null 行为）")
{
    CHECK_FALSE(windowBorderColor(false, true, kNone, kNone).has_value());
    CHECK_FALSE(windowBorderColor(false, false, kNone, kNone).has_value());
}
