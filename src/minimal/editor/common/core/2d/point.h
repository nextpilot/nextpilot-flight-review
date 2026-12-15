#pragma once

// 对位 VSCode src/vs/editor/common/core/2d/point.ts 的 Point。
// C++ 承载：坐标为 int（基准 number，编辑器内为像素/字符整数坐标）。
//   Point.equals(a, b)       → Point::equals（point.ts:8）
//   new Point(x, y)          → 构造（point.ts:11）
//   add/deltaX/deltaY/subtract/scale/mapComponents/isZero/withThreshold → 同名（point.ts:14-46）
//   toString                 → toString()（point.ts:22，QString 承载）

#include <QString>

#include <algorithm>

namespace nextpilot::plotscope::editor::core {

class Point
{
public:
    constexpr Point() = default;
    constexpr Point(int x, int y) : x(x), y(y) {}

    // 对位 static equals(a, b)（point.ts:8）。
    static bool equals(const Point &a, const Point &b) { return a.x == b.x && a.y == b.y; }

    // 对位 add(other)（point.ts:14）。
    constexpr Point add(const Point &other) const { return Point(x + other.x, y + other.y); }
    // 对位 deltaX(delta)（point.ts:17）。
    constexpr Point deltaX(int delta) const { return Point(x + delta, y); }
    // 对位 deltaY(delta)（point.ts:20）。
    constexpr Point deltaY(int delta) const { return Point(x, y + delta); }
    // 对位 subtract(other)（point.ts:33）。
    constexpr Point subtract(const Point &other) const { return Point(x - other.x, y - other.y); }
    // 对位 scale(factor)（point.ts:36）。
    constexpr Point scale(int factor) const { return Point(x * factor, y * factor); }

    // 对位 mapComponents(map)（point.ts:39）：逐分量映射。TS 回调形参换 C++ 模板可调用体。
    template <typename F> constexpr Point mapComponents(F map) const { return Point(map(x), map(y)); }

    // 对位 isZero()（point.ts:42）。
    constexpr bool isZero() const { return x == 0 && y == 0; }

    // 对位 withThreshold(threshold)（point.ts:45）：超过阈值的部分往回缩，落在阈值内归零。
    constexpr Point withThreshold(int threshold) const
    {
        return mapComponents([threshold](int axisVal) {
            if (axisVal > threshold)
            {
                return axisVal - threshold;
            }
            if (axisVal < -threshold)
            {
                return axisVal + threshold;
            }
            return 0;
        });
    }

    // 对位 toString()（point.ts:22）："(x,y)"。
    QString toString() const { return QStringLiteral("(%1,%2)").arg(x).arg(y); }

    int x = 0;
    int y = 0;
};

} // namespace nextpilot::plotscope::editor::core
