#pragma once

// 对位 VSCode src/vs/editor/common/core/2d/size.ts 的 Size2D。
// C++ 承载：宽高为 int（基准 number）。
//   Size2D.equals(a, b) → Size2D::equals（size.ts:9）
//   new Size2D(width, height) → 构造（size.ts:12）
//   add/deltaX/deltaY/subtract/scale/scaleWidth/mapComponents/isZero/transpose → 同名（size.ts:15-46）
//   toDimension()       → toDimension()（size.ts:49，返回本仓 base::IDimension）
//   toString            → toString()（size.ts:27）

#include <QString>

#include "editor/common/core/2d/dimension.h"

namespace nextpilot::plotscope::editor::core {

class Size2D
{
public:
    constexpr Size2D() = default;
    constexpr Size2D(int width, int height) : width(width), height(height) {}

    // 对位 static equals(a, b)（size.ts:9）。
    static bool equals(const Size2D &a, const Size2D &b) { return a.width == b.width && a.height == b.height; }

    // 对位 add(other)（size.ts:15）。
    constexpr Size2D add(const Size2D &other) const { return Size2D(width + other.width, height + other.height); }
    // 对位 deltaX(delta)（size.ts:18）。
    constexpr Size2D deltaX(int delta) const { return Size2D(width + delta, height); }
    // 对位 deltaY(delta)（size.ts:21）。
    constexpr Size2D deltaY(int delta) const { return Size2D(width, height + delta); }
    // 对位 subtract(other)（size.ts:33）。
    constexpr Size2D subtract(const Size2D &other) const { return Size2D(width - other.width, height - other.height); }
    // 对位 scale(factor)（size.ts:36）。
    constexpr Size2D scale(int factor) const { return Size2D(width * factor, height * factor); }
    // 对位 scaleWidth(factor)（size.ts:39）：只缩放宽。
    constexpr Size2D scaleWidth(int factor) const { return Size2D(width * factor, height); }

    // 对位 mapComponents(map)（size.ts:42）：逐分量映射。
    template <typename F> constexpr Size2D mapComponents(F map) const { return Size2D(map(width), map(height)); }

    // 对位 isZero()（size.ts:45）。
    constexpr bool isZero() const { return width == 0 && height == 0; }

    // 对位 transpose()（size.ts:48）：宽高互换。
    constexpr Size2D transpose() const { return Size2D(height, width); }

    // 对位 toDimension()（size.ts:51）：转 IDimension（本仓承载见 2d/dimension.h）。
    nextpilot::plotscope::base::IDimension toDimension() const
    {
        return nextpilot::plotscope::base::IDimension{width, height};
    }

    // 对位 toString()（size.ts:27）："(width,height)"。
    QString toString() const { return QStringLiteral("(%1,%2)").arg(width).arg(height); }

    int width = 0;
    int height = 0;
};

} // namespace nextpilot::plotscope::editor::core
