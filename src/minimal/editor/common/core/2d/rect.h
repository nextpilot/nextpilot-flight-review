#pragma once

// 对位 VSCode src/vs/editor/common/core/2d/rect.ts 的 Rect。
// C++ 承载：四元为 int；构造期非法（left > right / top > bottom）抛
// std::invalid_argument，对位基准 BugIndicatingError（rect.ts:62/65）。
//   静态工厂 fromPoint/fromPoints/fromPointSize/fromLeftTopRightBottom/
//   fromLeftTopWidthHeight/fromRanges/hull（rect.ts:12-36）
//   withMargin 三重载、intersectVertical/intersectHorizontal、intersect/union/
//   containsRect/containsPoint、deltaLeft/deltaBottom、get 四角、
//   getHorizontalRange/getVerticalRange/withHorizontalRange/withVerticalRange、
//   getSize（rect.ts:69-270）
// 裁剪登记：toStyles()（rect.ts:244）为 DOM/CSS 专用，Qt 侧由样式系统承载，不立同名方法。

#include <QString>

#include <algorithm>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include "editor/common/core/2d/point.h"
#include "editor/common/core/2d/size.h"
#include "editor/common/core/ranges/offsetRange.h"

namespace nextpilot::plotscope::editor::core {

class Rect
{
public:
    // 对位 fromPoint(point)（rect.ts:12）。
    static Rect fromPoint(const Point &point) { return Rect(point.x, point.y, point.x, point.y); }
    // 对位 fromPoints(topLeft, bottomRight)（rect.ts:16）。
    static Rect fromPoints(const Point &topLeft, const Point &bottomRight)
    {
        return Rect(topLeft.x, topLeft.y, bottomRight.x, bottomRight.y);
    }
    // 对位 fromPointSize(point, size)（rect.ts:20）：size 以 Point 表达。
    static Rect fromPointSize(const Point &point, const Point &size)
    {
        return Rect(point.x, point.y, point.x + size.x, point.y + size.y);
    }
    // 对位 fromLeftTopRightBottom(left, top, right, bottom)（rect.ts:24）。
    static Rect fromLeftTopRightBottom(int left, int top, int right, int bottom)
    {
        return Rect(left, top, right, bottom);
    }
    // 对位 fromLeftTopWidthHeight(left, top, width, height)（rect.ts:28）。
    static Rect fromLeftTopWidthHeight(int left, int top, int width, int height)
    {
        return Rect(left, top, left + width, top + height);
    }
    // 对位 fromRanges(leftRight, topBottom)（rect.ts:32）。
    static Rect fromRanges(const OffsetRange &leftRight, const OffsetRange &topBottom)
    {
        return Rect(leftRight.start, topBottom.start, leftRight.endExclusive, topBottom.endExclusive);
    }
    // 对位 hull(rects)（rect.ts:36）：包围盒。哨兵取 int 极值（对位 Number.MAX/MIN_SAFE_INTEGER 的
    // 「先取极反值再逐步收拢」语义）。
    static Rect hull(const std::vector<Rect> &rects)
    {
        int left = std::numeric_limits<int>::max();
        int top = std::numeric_limits<int>::max();
        int right = std::numeric_limits<int>::lowest();
        int bottom = std::numeric_limits<int>::lowest();
        for (const Rect &rect : rects)
        {
            left = std::min(left, rect.left);
            top = std::min(top, rect.top);
            right = std::max(right, rect.right);
            bottom = std::max(bottom, rect.bottom);
        }
        return Rect(left, top, right, bottom);
    }

    // 对位 get width / get height（rect.ts:52/53）。
    int width() const { return right - left; }
    int height() const { return bottom - top; }

    // 对位 constructor（rect.ts:55-67）：非法区间抛错（基准 BugIndicatingError）。
    Rect(int left, int top, int right, int bottom) : left(left), top(top), right(right), bottom(bottom)
    {
        if (left > right)
        {
            throw std::invalid_argument(
                QStringLiteral("Invalid arguments: Horizontally offset by %1").arg(left - right).toStdString());
        }
        if (top > bottom)
        {
            throw std::invalid_argument(
                QStringLiteral("Invalid arguments: Vertically offset by %1").arg(top - bottom).toStdString());
        }
    }

    // 对位 withMargin 三重载（rect.ts:69-98）：单值 / 垂直+水平 / 四边各自。
    Rect withMargin(int marginOrVerticalOrTop) const
    {
        return withMargin(marginOrVerticalOrTop, marginOrVerticalOrTop, marginOrVerticalOrTop, marginOrVerticalOrTop);
    }
    Rect withMargin(int marginVertical, int marginHorizontal) const
    {
        return withMargin(marginVertical, marginHorizontal, marginVertical, marginHorizontal);
    }
    Rect withMargin(int marginTop, int marginRight, int marginBottom, int marginLeft) const
    {
        return Rect(left - marginLeft, top - marginTop, right + marginRight, bottom + marginBottom);
    }

    // 对位 intersectVertical(range)（rect.ts:100）。
    Rect intersectVertical(const OffsetRange &range) const
    {
        int newTop = std::max(top, range.start);
        int newBottom = std::min(bottom, range.endExclusive);
        return Rect(left, newTop, right, std::max(newTop, newBottom));
    }
    // 对位 intersectHorizontal(range)（rect.ts:111）。
    Rect intersectHorizontal(const OffsetRange &range) const
    {
        int newLeft = std::max(left, range.start);
        int newRight = std::min(right, range.endExclusive);
        return Rect(newLeft, top, std::max(newLeft, newRight), bottom);
    }

    // 对位 toString()（rect.ts:122）。
    QString toString() const
    {
        return QStringLiteral("Rect{(%1,%2), (%3,%4)}").arg(left).arg(top).arg(right).arg(bottom);
    }

    // 对位 intersect(parent)（rect.ts:126）：不相交返回 std::nullopt（基准 undefined）。
    std::optional<Rect> intersect(const Rect &parent) const
    {
        int newLeft = std::max(left, parent.left);
        int newRight = std::min(right, parent.right);
        int newTop = std::max(top, parent.top);
        int newBottom = std::min(bottom, parent.bottom);
        if (newLeft > newRight || newTop > newBottom)
        {
            return std::nullopt;
        }
        return Rect(newLeft, newTop, newRight, newBottom);
    }

    // 对位 union(other)（rect.ts:139）。
    Rect unionRect(const Rect &other) const
    {
        return Rect(std::min(left, other.left), std::min(top, other.top), std::max(right, other.right),
                    std::max(bottom, other.bottom));
    }

    // 对位 containsRect(other)（rect.ts:148）。
    bool containsRect(const Rect &other) const
    {
        return left <= other.left && top <= other.top && right >= other.right && bottom >= other.bottom;
    }
    // 对位 containsPoint(point)（rect.ts:155）。
    bool containsPoint(const Point &point) const
    {
        return left <= point.x && top <= point.y && right >= point.x && bottom >= point.y;
    }

    // 对位 deltaLeft(delta)（rect.ts:220）。
    Rect deltaLeft(int delta) const { return Rect(left + delta, top, right, bottom); }
    // 对位 deltaBottom(delta)（rect.ts:224）。
    Rect deltaBottom(int delta) const { return Rect(left, top, right, bottom + delta); }

    // 对位 getLeftBottom/getRightBottom/getLeftTop/getRightTop（rect.ts:228-240）。
    Point getLeftBottom() const { return Point(left, bottom); }
    Point getRightBottom() const { return Point(right, bottom); }
    Point getLeftTop() const { return Point(left, top); }
    Point getRightTop() const { return Point(right, top); }

    // 裁剪登记：toStyles()（rect.ts:244）DOM/CSS 专用，不承载（见头注释）。

    // 对位 getHorizontalRange()（rect.ts:254）。
    OffsetRange getHorizontalRange() const { return OffsetRange(left, right); }
    // 对位 getVerticalRange()（rect.ts:258）。
    OffsetRange getVerticalRange() const { return OffsetRange(top, bottom); }
    // 对位 withHorizontalRange(range)（rect.ts:262）。
    Rect withHorizontalRange(const OffsetRange &range) const
    {
        return Rect(range.start, top, range.endExclusive, bottom);
    }
    // 对位 withVerticalRange(range)（rect.ts:266）。
    Rect withVerticalRange(const OffsetRange &range) const
    {
        return Rect(left, range.start, right, range.endExclusive);
    }
    // 对位 getSize()（rect.ts:270）。
    Size2D getSize() const { return Size2D(width(), height()); }

    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

} // namespace nextpilot::plotscope::editor::core
