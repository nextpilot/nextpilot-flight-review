#pragma once

// 对位 VSCode src/vs/editor/common/core/ranges/lineRange.ts 的 LineRange /
// ISerializedLineRange / LineRangeSet。
// C++ 承载：1 基行区间 [startLineNumber, endLineNumberExclusive)，成员为 int；
// 构造期 start > endExclusive 抛 std::invalid_argument，对位基准
// BugIndicatingError（lineRange.ts:92）。
//   ISerializedLineRange → std::pair<int, int>（lineRange.ts:249）
//   LineRange 全方法面（lineRange.ts:16-241）
//   LineRangeSet 全方法面（lineRange.ts:252-414）
// 裁剪登记：compareByStart（lineRange.ts:28）为 TS 比较器常量（compareBy/numberComparator
// 属 base/common/arrays.ts），C++ 侧比较在消费点以 lambda 表达，不立同名常量。

#include <QString>
#include <QStringList>

#include <algorithm>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "editor/common/core/range.h"
#include "editor/common/core/ranges/offsetRange.h"

namespace nextpilot::plotscope::editor::core {

class LineRangeSet; // 前置声明：LineRange::joinMany 返回其结果

// 对位 ISerializedLineRange（lineRange.ts:249）：[startLineNumber, endLineNumberExclusive]。
using ISerializedLineRange = std::pair<int, int>;

// 对位 LineRange：1 基行区间。
class LineRange
{
public:
    // 对位 static ofLength(startLineNumber, length)（lineRange.ts:16）。
    static LineRange ofLength(int startLineNumber, int length)
    {
        return LineRange(startLineNumber, startLineNumber + length);
    }
    // 对位 static fromRange(range)（lineRange.ts:20）。
    static LineRange fromRange(const Range &range) { return LineRange(range.startLineNumber, range.endLineNumber); }
    // 对位 static fromRangeInclusive(range)（lineRange.ts:24）。
    static LineRange fromRangeInclusive(const Range &range)
    {
        return LineRange(range.startLineNumber, range.endLineNumber + 1);
    }
    // 对位 static subtract(a, b)（lineRange.ts:30）：b 为 nullopt 时返回 [a]（基准 undefined）。
    static std::vector<LineRange> subtract(const LineRange &a, const std::optional<LineRange> &b)
    {
        if (!b)
        {
            return {a};
        }
        if (a.startLineNumber < b->startLineNumber && b->endLineNumberExclusive < a.endLineNumberExclusive)
        {
            return {LineRange(a.startLineNumber, b->startLineNumber),
                    LineRange(b->endLineNumberExclusive, a.endLineNumberExclusive)};
        }
        if (b->startLineNumber <= a.startLineNumber && a.endLineNumberExclusive <= b->endLineNumberExclusive)
        {
            return {};
        }
        if (b->endLineNumberExclusive < a.endLineNumberExclusive)
        {
            return {LineRange(std::max(b->endLineNumberExclusive, a.startLineNumber), a.endLineNumberExclusive)};
        }
        return {LineRange(a.startLineNumber, std::min(b->startLineNumber, a.endLineNumberExclusive))};
    }

    // 对位 static joinMany(lineRanges)（lineRange.ts:51）：多组行区间求并。
    // 定义放在 LineRangeSet 之后（需要完整类型）。
    static std::vector<LineRange> joinMany(const std::vector<std::vector<LineRange>> &lineRanges);

    // 对位 static join(lineRanges)（lineRange.ts:62）：空数组抛错（基准 BugIndicatingError）。
    static LineRange join(const std::vector<LineRange> &lineRanges)
    {
        if (lineRanges.empty())
        {
            throw std::invalid_argument(std::string("lineRanges cannot be empty"));
        }
        int startLineNumber = lineRanges[0].startLineNumber;
        int endLineNumberExclusive = lineRanges[0].endLineNumberExclusive;
        for (size_t i = 1; i < lineRanges.size(); i++)
        {
            startLineNumber = std::min(startLineNumber, lineRanges[i].startLineNumber);
            endLineNumberExclusive = std::max(endLineNumberExclusive, lineRanges[i].endLineNumberExclusive);
        }
        return LineRange(startLineNumber, endLineNumberExclusive);
    }

    // 对位 static deserialize(lineRange)（lineRange.ts:78）。
    static LineRange deserialize(const ISerializedLineRange &lineRange)
    {
        return LineRange(lineRange.first, lineRange.second);
    }

    // 对位 constructor（lineRange.ts:92）。
    LineRange(int startLineNumber, int endLineNumberExclusive)
        : startLineNumber(startLineNumber), endLineNumberExclusive(endLineNumberExclusive)
    {
        if (startLineNumber > endLineNumberExclusive)
        {
            throw std::invalid_argument(QStringLiteral("startLineNumber %1 cannot be after endLineNumberExclusive %2")
                                            .arg(startLineNumber)
                                            .arg(endLineNumberExclusive)
                                            .toStdString());
        }
    }

    // 对位 contains(lineNumber)（lineRange.ts:106）。
    bool contains(int lineNumber) const { return startLineNumber <= lineNumber && lineNumber < endLineNumberExclusive; }
    // 对位 containsRange(range)（lineRange.ts:110）。
    bool containsRange(const LineRange &range) const
    {
        return startLineNumber <= range.startLineNumber && range.endLineNumberExclusive <= endLineNumberExclusive;
    }

    // 对位 get isEmpty（lineRange.ts:117）。
    bool isEmpty() const { return startLineNumber == endLineNumberExclusive; }

    // 对位 delta(offset)（lineRange.ts:124）/ deltaLength(offset)（lineRange.ts:128）。
    LineRange delta(int offset) const { return LineRange(startLineNumber + offset, endLineNumberExclusive + offset); }
    LineRange deltaLength(int offset) const { return LineRange(startLineNumber, endLineNumberExclusive + offset); }

    // 对位 get length（lineRange.ts:135）。
    int length() const { return endLineNumberExclusive - startLineNumber; }

    // 对位 join(other)（lineRange.ts:142）。
    LineRange join(const LineRange &other) const
    {
        return LineRange(std::min(startLineNumber, other.startLineNumber),
                         std::max(endLineNumberExclusive, other.endLineNumberExclusive));
    }

    // 对位 toString()（lineRange.ts:149）。
    QString toString() const { return QStringLiteral("[%1,%2)").arg(startLineNumber).arg(endLineNumberExclusive); }

    // 对位 intersect(other)（lineRange.ts:157）：不相触返回 nullopt，相触返回空区间。
    std::optional<LineRange> intersect(const LineRange &other) const
    {
        int newStartLineNumber = std::max(startLineNumber, other.startLineNumber);
        int newEndLineNumberExclusive = std::min(endLineNumberExclusive, other.endLineNumberExclusive);
        if (newStartLineNumber <= newEndLineNumberExclusive)
        {
            return LineRange(newStartLineNumber, newEndLineNumberExclusive);
        }
        return std::nullopt;
    }

    // 对位 intersectsStrict(other)（lineRange.ts:166）/ intersectsOrTouches(other)（lineRange.ts:170）。
    bool intersectsStrict(const LineRange &other) const
    {
        return startLineNumber < other.endLineNumberExclusive && other.startLineNumber < endLineNumberExclusive;
    }
    bool intersectsOrTouches(const LineRange &other) const
    {
        return startLineNumber <= other.endLineNumberExclusive && other.startLineNumber <= endLineNumberExclusive;
    }

    // 对位 equals(b)（lineRange.ts:174）。
    bool equals(const LineRange &b) const
    {
        return startLineNumber == b.startLineNumber && endLineNumberExclusive == b.endLineNumberExclusive;
    }

    // 对位 toInclusiveRange()（lineRange.ts:178）：空区间返回 nullopt（基准 null）；
    // 列取 int 上限（对位 Number.MAX_SAFE_INTEGER 的「到行尾」语义）。
    std::optional<Range> toInclusiveRange() const
    {
        if (isEmpty())
        {
            return std::nullopt;
        }
        return Range(startLineNumber, 1, endLineNumberExclusive - 1, std::numeric_limits<int>::max());
    }

    // 对位 toExclusiveRange()（lineRange.ts:188）：基准已标注 deprecated，终点不保证合法。
    Range toExclusiveRange() const { return Range(startLineNumber, 1, endLineNumberExclusive, 1); }

    // 对位 mapToLineArray(f)（lineRange.ts:192）/ forEach(f)（lineRange.ts:200）。
    template <typename F> auto mapToLineArray(F f) const -> std::vector<decltype(f(std::declval<int>()))>
    {
        std::vector<decltype(f(startLineNumber))> result;
        for (int lineNumber = startLineNumber; lineNumber < endLineNumberExclusive; lineNumber++)
        {
            result.push_back(f(lineNumber));
        }
        return result;
    }
    template <typename F> void forEach(F f) const
    {
        for (int lineNumber = startLineNumber; lineNumber < endLineNumberExclusive; lineNumber++)
        {
            f(lineNumber);
        }
    }

    // 对位 serialize()（lineRange.ts:209）。
    ISerializedLineRange serialize() const { return {startLineNumber, endLineNumberExclusive}; }

    // 对位 toOffsetRange()（lineRange.ts:217）：1 基 → 0 基（减 1）。
    OffsetRange toOffsetRange() const { return OffsetRange(startLineNumber - 1, endLineNumberExclusive - 1); }

    // 对位 distanceToRange(other)（lineRange.ts:221）。
    int distanceToRange(const LineRange &other) const
    {
        if (endLineNumberExclusive <= other.startLineNumber)
        {
            return other.startLineNumber - endLineNumberExclusive;
        }
        if (other.endLineNumberExclusive <= startLineNumber)
        {
            return startLineNumber - other.endLineNumberExclusive;
        }
        return 0;
    }
    // 对位 distanceToLine(lineNumber)（lineRange.ts:231）。
    int distanceToLine(int lineNumber) const
    {
        if (contains(lineNumber))
        {
            return 0;
        }
        if (lineNumber < startLineNumber)
        {
            return startLineNumber - lineNumber;
        }
        return lineNumber - endLineNumberExclusive;
    }

    // 对位 addMargin(marginTop, marginBottom)（lineRange.ts:241）。
    LineRange addMargin(int marginTop, int marginBottom) const
    {
        return LineRange(startLineNumber - marginTop, endLineNumberExclusive + marginBottom);
    }

    int startLineNumber = 1;
    int endLineNumberExclusive = 1;
};

// 对位 LineRangeSet（lineRange.ts:252）：内部保持按 start 排序、两两不相交不相触。
class LineRangeSet
{
public:
    // 对位 constructor（lineRange.ts:253）：入参视为已归一区间。
    explicit LineRangeSet(const std::vector<LineRange> &normalizedRanges = {}) : _normalizedRanges(normalizedRanges) {}

    // 对位 get ranges（lineRange.ts:262）。
    const std::vector<LineRange> &ranges() const { return _normalizedRanges; }

    // 对位 addRange(range)（lineRange.ts:266）：空区间直接返回；查找相触段并合并。
    // findFirstIdxMonotonousOrArrLen / findLastIdxMonotonous 为基准 base/common/arraysFind.ts
    // 的单调查找，此处按同语义就地实现（头注释登记，不立 base 层文件）。
    void addRange(const LineRange &range)
    {
        if (range.length() == 0)
        {
            return;
        }
        size_t joinRangeStartIdx = 0;
        while (joinRangeStartIdx < _normalizedRanges.size() &&
               _normalizedRanges[joinRangeStartIdx].endLineNumberExclusive < range.startLineNumber)
        {
            joinRangeStartIdx++;
        }
        size_t joinRangeEndIdxExclusive = joinRangeStartIdx;
        while (joinRangeEndIdxExclusive < _normalizedRanges.size() &&
               _normalizedRanges[joinRangeEndIdxExclusive].startLineNumber <= range.endLineNumberExclusive)
        {
            joinRangeEndIdxExclusive++;
        }

        if (joinRangeStartIdx == joinRangeEndIdxExclusive)
        {
            _normalizedRanges.insert(_normalizedRanges.begin() + static_cast<long>(joinRangeStartIdx), range);
        }
        else if (joinRangeStartIdx == joinRangeEndIdxExclusive - 1)
        {
            _normalizedRanges[static_cast<long>(joinRangeStartIdx)] = _normalizedRanges[joinRangeStartIdx].join(range);
        }
        else
        {
            LineRange joinRange =
                _normalizedRanges[joinRangeStartIdx].join(_normalizedRanges[joinRangeEndIdxExclusive - 1]).join(range);
            _normalizedRanges[static_cast<long>(joinRangeStartIdx)] = joinRange;
            _normalizedRanges.erase(_normalizedRanges.begin() + static_cast<long>(joinRangeStartIdx) + 1,
                                    _normalizedRanges.begin() + static_cast<long>(joinRangeEndIdxExclusive));
        }
    }

    // 对位 contains(lineNumber)（lineRange.ts:293）。
    bool contains(int lineNumber) const
    {
        const LineRange *last = nullptr;
        for (const LineRange &r : _normalizedRanges)
        {
            if (r.startLineNumber <= lineNumber)
            {
                last = &r;
            }
        }
        return last != nullptr && last->endLineNumberExclusive > lineNumber;
    }

    // 对位 intersects(range)（lineRange.ts:298）。
    bool intersects(const LineRange &range) const
    {
        const LineRange *last = nullptr;
        for (const LineRange &r : _normalizedRanges)
        {
            if (r.startLineNumber < range.endLineNumberExclusive)
            {
                last = &r;
            }
        }
        return last != nullptr && last->endLineNumberExclusive > range.startLineNumber;
    }

    // 对位 getUnion(other)（lineRange.ts:303）：双指针归并合并。
    LineRangeSet getUnion(const LineRangeSet &other) const
    {
        if (_normalizedRanges.empty())
        {
            return other;
        }
        if (other._normalizedRanges.empty())
        {
            return *this;
        }

        std::vector<LineRange> result;
        size_t i1 = 0;
        size_t i2 = 0;
        std::optional<LineRange> current;
        while (i1 < _normalizedRanges.size() || i2 < other._normalizedRanges.size())
        {
            std::optional<LineRange> next;
            if (i1 < _normalizedRanges.size() && i2 < other._normalizedRanges.size())
            {
                if (_normalizedRanges[i1].startLineNumber < other._normalizedRanges[i2].startLineNumber)
                {
                    next = _normalizedRanges[i1];
                    i1++;
                }
                else
                {
                    next = other._normalizedRanges[i2];
                    i2++;
                }
            }
            else if (i1 < _normalizedRanges.size())
            {
                next = _normalizedRanges[i1];
                i1++;
            }
            else
            {
                next = other._normalizedRanges[i2];
                i2++;
            }

            if (!current)
            {
                current = next;
            }
            else if (current->endLineNumberExclusive >= next->startLineNumber)
            {
                current = LineRange(current->startLineNumber,
                                    std::max(current->endLineNumberExclusive, next->endLineNumberExclusive));
            }
            else
            {
                result.push_back(*current);
                current = next;
            }
        }
        if (current)
        {
            result.push_back(*current);
        }
        return LineRangeSet(result);
    }

    // 对位 subtractFrom(range)（lineRange.ts:357）：从 range 中挖去本集合。
    LineRangeSet subtractFrom(const LineRange &range) const
    {
        size_t joinRangeStartIdx = 0;
        while (joinRangeStartIdx < _normalizedRanges.size() &&
               _normalizedRanges[joinRangeStartIdx].endLineNumberExclusive < range.startLineNumber)
        {
            joinRangeStartIdx++;
        }
        size_t joinRangeEndIdxExclusive = joinRangeStartIdx;
        while (joinRangeEndIdxExclusive < _normalizedRanges.size() &&
               _normalizedRanges[joinRangeEndIdxExclusive].startLineNumber <= range.endLineNumberExclusive)
        {
            joinRangeEndIdxExclusive++;
        }

        if (joinRangeStartIdx == joinRangeEndIdxExclusive)
        {
            return LineRangeSet({range});
        }

        std::vector<LineRange> result;
        int startLineNumber = range.startLineNumber;
        for (size_t i = joinRangeStartIdx; i < joinRangeEndIdxExclusive; i++)
        {
            const LineRange &r = _normalizedRanges[i];
            if (r.startLineNumber > startLineNumber)
            {
                result.push_back(LineRange(startLineNumber, r.startLineNumber));
            }
            startLineNumber = r.endLineNumberExclusive;
        }
        if (startLineNumber < range.endLineNumberExclusive)
        {
            result.push_back(LineRange(startLineNumber, range.endLineNumberExclusive));
        }
        return LineRangeSet(result);
    }

    // 对位 toString()（lineRange.ts:383）。
    QString toString() const
    {
        QStringList parts;
        for (const LineRange &r : _normalizedRanges)
        {
            parts << r.toString();
        }
        return parts.join(QStringLiteral(", "));
    }

    // 对位 getIntersection(other)（lineRange.ts:387）。
    LineRangeSet getIntersection(const LineRangeSet &other) const
    {
        std::vector<LineRange> result;
        size_t i1 = 0;
        size_t i2 = 0;
        while (i1 < _normalizedRanges.size() && i2 < other._normalizedRanges.size())
        {
            const LineRange &r1 = _normalizedRanges[i1];
            const LineRange &r2 = other._normalizedRanges[i2];
            std::optional<LineRange> i = r1.intersect(r2);
            if (i && !i->isEmpty())
            {
                result.push_back(*i);
            }
            if (r1.endLineNumberExclusive < r2.endLineNumberExclusive)
            {
                i1++;
            }
            else
            {
                i2++;
            }
        }
        return LineRangeSet(result);
    }

    // 对位 getWithDelta(value)（lineRange.ts:411）。
    LineRangeSet getWithDelta(int value) const
    {
        std::vector<LineRange> shifted;
        shifted.reserve(_normalizedRanges.size());
        for (const LineRange &r : _normalizedRanges)
        {
            shifted.push_back(r.delta(value));
        }
        return LineRangeSet(shifted);
    }

private:
    std::vector<LineRange> _normalizedRanges;
};

// 对位 static joinMany(lineRanges)（lineRange.ts:51）：多组行区间求并。
inline std::vector<LineRange> LineRange::joinMany(const std::vector<std::vector<LineRange>> &lineRanges)
{
    if (lineRanges.empty())
    {
        return {};
    }
    LineRangeSet result(lineRanges[0]);
    for (size_t i = 1; i < lineRanges.size(); i++)
    {
        result = result.getUnion(LineRangeSet(lineRanges[i]));
    }
    return result.ranges();
}

} // namespace nextpilot::plotscope::editor::core
