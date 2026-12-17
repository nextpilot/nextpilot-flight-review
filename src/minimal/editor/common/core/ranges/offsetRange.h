#pragma once

// 对位 VSCode src/vs/editor/common/core/ranges/offsetRange.ts 的 IOffsetRange /
// OffsetRange / OffsetRangeSet。
// C++ 承载：0 基偏移区间，start/endExclusive 为 int；构造期 start > endExclusive 抛
// std::invalid_argument，对位基准 BugIndicatingError（offsetRange.ts:62）。
//   IOffsetRange.start/endExclusive → 同名成员（offsetRange.ts:15/16）
//   OffsetRange 全方法面：fromTo/equals/addRange/tryCreate/ofLength/ofStartAndLength/
//   emptyAt/delta*/length/equals/containsRange/contains/join/intersect/
//   intersectionLength/intersects/intersectsOrTouches/isBefore/isAfter/slice/
//   substring/clip/clipCyclic/map/forEach/joinRightTouching/withMargin（offsetRange.ts:17-228）
//   OffsetRangeSet 全方法面（offsetRange.ts:230-289）

#include <QString>
#include <QStringList>

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::editor::core {

// 对位 offsetRange.ts :8 IOffsetRange：偏移区间只读数据接口。
// OffsetRange implements IOffsetRange —— 字段上提到接口，实现继承（一比一 implements）。
struct IOffsetRange
{
    int start = 0;
    int endExclusive = 0;
};

// 对位 OffsetRange implements IOffsetRange：0 基偏移区间 [start, endExclusive)。
class OffsetRange : public IOffsetRange
{
public:
    // 对位 fromTo(start, endExclusive)（offsetRange.ts:17）。
    static OffsetRange fromTo(int start, int endExclusive) { return OffsetRange(start, endExclusive); }
    // 对位 static equals(r1, r2)（offsetRange.ts:21）。
    static bool equals(const OffsetRange &r1, const OffsetRange &r2)
    {
        return r1.start == r2.start && r1.endExclusive == r2.endExclusive;
    }
    // 对位 static addRange(range, sortedRanges)（offsetRange.ts:25）：把 range 按序并入
    // 已排序区间数组（原地修改，合并相接/相交项）。
    static void addRange(const OffsetRange &range, std::vector<OffsetRange> &sortedRanges)
    {
        size_t i = 0;
        while (i < sortedRanges.size() && sortedRanges[i].endExclusive < range.start)
        {
            i++;
        }
        size_t j = i;
        while (j < sortedRanges.size() && sortedRanges[j].start <= range.endExclusive)
        {
            j++;
        }
        if (i == j)
        {
            sortedRanges.insert(sortedRanges.begin() + static_cast<long>(i), range);
        }
        else
        {
            int start = std::min(range.start, sortedRanges[i].start);
            int end = std::max(range.endExclusive, sortedRanges[j - 1].endExclusive);
            sortedRanges[static_cast<long>(i)] = OffsetRange(start, end);
            sortedRanges.erase(sortedRanges.begin() + static_cast<long>(i) + 1,
                               sortedRanges.begin() + static_cast<long>(j));
        }
    }
    // 对位 static tryCreate(start, endExclusive)（offsetRange.ts:43）：非法返回 nullopt。
    static std::optional<OffsetRange> tryCreate(int start, int endExclusive)
    {
        if (start > endExclusive)
        {
            return std::nullopt;
        }
        return OffsetRange(start, endExclusive);
    }
    // 对位 static ofLength(length)（offsetRange.ts:50）。
    static OffsetRange ofLength(int length) { return OffsetRange(0, length); }
    // 对位 static ofStartAndLength(start, length)（offsetRange.ts:54）。
    static OffsetRange ofStartAndLength(int start, int length) { return OffsetRange(start, start + length); }
    // 对位 static emptyAt(offset)（offsetRange.ts:58）。
    static OffsetRange emptyAt(int offset) { return OffsetRange(offset, offset); }

    // 对位 constructor（offsetRange.ts:62）。
    OffsetRange(int start, int endExclusive) : IOffsetRange{start, endExclusive}
    {
        if (start > endExclusive)
        {
            throw std::invalid_argument(
                QStringLiteral("Invalid range: [%1, %2)").arg(start).arg(endExclusive).toStdString());
        }
    }

    // 对位 get isEmpty（offsetRange.ts:68）。
    bool isEmpty() const { return start == endExclusive; }

    // 对位 delta/deltaStart/deltaEnd（offsetRange.ts:72-80）。
    OffsetRange delta(int offset) const { return OffsetRange(start + offset, endExclusive + offset); }
    OffsetRange deltaStart(int offset) const { return OffsetRange(start + offset, endExclusive); }
    OffsetRange deltaEnd(int offset) const { return OffsetRange(start, endExclusive + offset); }

    // 对位 get length（offsetRange.ts:84）。
    int length() const { return endExclusive - start; }

    // 对位 toString()（offsetRange.ts:88）。
    QString toString() const { return QStringLiteral("[%1, %2)").arg(start).arg(endExclusive); }

    // 对位 equals(other)（offsetRange.ts:92）。
    bool equals(const OffsetRange &other) const { return start == other.start && endExclusive == other.endExclusive; }

    // 对位 containsRange(other)（offsetRange.ts:96）。
    bool containsRange(const OffsetRange &other) const
    {
        return start <= other.start && other.endExclusive <= endExclusive;
    }
    // 对位 contains(offset)（offsetRange.ts:100）。
    bool contains(int offset) const { return start <= offset && offset < endExclusive; }

    // 对位 join(other)（offsetRange.ts:108）：包含两者的最小区间。
    OffsetRange join(const OffsetRange &other) const
    {
        return OffsetRange(std::min(start, other.start), std::max(endExclusive, other.endExclusive));
    }

    // 对位 intersect(other)（offsetRange.ts:118）：不相触返回 nullopt，相触不相交返回空区间。
    std::optional<OffsetRange> intersect(const OffsetRange &other) const
    {
        int newStart = std::max(start, other.start);
        int end = std::min(endExclusive, other.endExclusive);
        if (newStart <= end)
        {
            return OffsetRange(newStart, end);
        }
        return std::nullopt;
    }

    // 对位 intersectionLength(range)（offsetRange.ts:127）。
    int intersectionLength(const OffsetRange &range) const
    {
        int newStart = std::max(start, range.start);
        int end = std::min(endExclusive, range.endExclusive);
        return std::max(0, end - newStart);
    }

    // 对位 intersects(other)（offsetRange.ts:137）：空区间恒 false。
    bool intersects(const OffsetRange &other) const
    {
        int newStart = std::max(start, other.start);
        int end = std::min(endExclusive, other.endExclusive);
        return newStart < end;
    }

    // 对位 intersectsOrTouches(other)（offsetRange.ts:143）。
    bool intersectsOrTouches(const OffsetRange &other) const
    {
        int newStart = std::max(start, other.start);
        int end = std::min(endExclusive, other.endExclusive);
        return newStart <= end;
    }

    // 对位 isBefore/isAfter（offsetRange.ts:149/153）。
    bool isBefore(const OffsetRange &other) const { return endExclusive <= other.start; }
    bool isAfter(const OffsetRange &other) const { return start >= other.endExclusive; }

    // 对位 slice(arr)（offsetRange.ts:157）：取数组切片；越界按 TS Array.prototype.slice
    // 语义收敛到数组长度。
    template <typename T> std::vector<T> slice(const std::vector<T> &arr) const
    {
        const int end = std::min(endExclusive, static_cast<int>(arr.size()));
        if (start >= end)
        {
            return {};
        }
        return std::vector<T>(arr.begin() + static_cast<long>(start), arr.begin() + static_cast<long>(end));
    }

    // 对位 substring(str)（offsetRange.ts:161）：QString 按 UTF-16 码元切，与基准 string 一致。
    QString substring(const QString &str) const { return str.mid(start, endExclusive - start); }

    // 对位 clip(value)（offsetRange.ts:169）：夹取到区间内；空区间抛错（基准 BugIndicatingError）。
    int clip(int value) const
    {
        if (isEmpty())
        {
            throw std::invalid_argument(QStringLiteral("Invalid clipping range: %1").arg(toString()).toStdString());
        }
        return std::max(start, std::min(endExclusive - 1, value));
    }

    // 对位 clipCyclic(value)（offsetRange.ts:182）：循环夹取；空区间抛错。
    int clipCyclic(int value) const
    {
        if (isEmpty())
        {
            throw std::invalid_argument(QStringLiteral("Invalid clipping range: %1").arg(toString()).toStdString());
        }
        if (value < start)
        {
            return endExclusive - ((start - value) % length());
        }
        if (value >= endExclusive)
        {
            return start + ((value - start) % length());
        }
        return value;
    }

    // 对位 map(f)（offsetRange.ts:195）/ forEach(f)（offsetRange.ts:203）。
    template <typename F> auto map(F f) const -> std::vector<decltype(f(std::declval<int>()))>
    {
        std::vector<decltype(f(start))> result;
        for (int i = start; i < endExclusive; i++)
        {
            result.push_back(f(i));
        }
        return result;
    }
    template <typename F> void forEach(F f) const
    {
        for (int i = start; i < endExclusive; i++)
        {
            f(i);
        }
    }

    // 对位 joinRightTouching(range)（offsetRange.ts:213）：不相触抛错。
    OffsetRange joinRightTouching(const OffsetRange &range) const
    {
        if (endExclusive != range.start)
        {
            throw std::invalid_argument(
                QStringLiteral("Invalid join: %1 and %2").arg(toString(), range.toString()).toStdString());
        }
        return OffsetRange(start, range.endExclusive);
    }

    // 对位 withMargin 双重载（offsetRange.ts:220-228）。
    OffsetRange withMargin(int marginStart) const { return withMargin(marginStart, marginStart); }
    OffsetRange withMargin(int marginStart, int marginEnd) const
    {
        return OffsetRange(start - marginStart, endExclusive + marginEnd);
    }
};

// 对位 OffsetRangeSet（offsetRange.ts:230）：内部保持按 start 排序、两两不相交不相触。
class OffsetRangeSet
{
public:
    // 对位 get ranges（offsetRange.ts:233）：副本。
    std::vector<OffsetRange> ranges() const { return _sortedRanges; }

    // 对位 addRange(range)（offsetRange.ts:237）：与 static OffsetRange.addRange 同算法。
    void addRange(const OffsetRange &range)
    {
        size_t i = 0;
        while (i < _sortedRanges.size() && _sortedRanges[i].endExclusive < range.start)
        {
            i++;
        }
        size_t j = i;
        while (j < _sortedRanges.size() && _sortedRanges[j].start <= range.endExclusive)
        {
            j++;
        }
        if (i == j)
        {
            _sortedRanges.insert(_sortedRanges.begin() + static_cast<long>(i), range);
        }
        else
        {
            int start = std::min(range.start, _sortedRanges[i].start);
            int end = std::max(range.endExclusive, _sortedRanges[j - 1].endExclusive);
            _sortedRanges[static_cast<long>(i)] = OffsetRange(start, end);
            _sortedRanges.erase(_sortedRanges.begin() + static_cast<long>(i) + 1,
                                _sortedRanges.begin() + static_cast<long>(j));
        }
    }

    // 对位 toString()（offsetRange.ts:255）。
    QString toString() const
    {
        QStringList parts;
        for (const OffsetRange &r : _sortedRanges)
        {
            parts << r.toString();
        }
        return parts.join(QStringLiteral(", "));
    }

    // 对位 intersectsStrict(other)（offsetRange.ts:262）：两集合存在共含值。
    bool intersectsStrict(const OffsetRange &other) const
    {
        size_t i = 0;
        while (i < _sortedRanges.size() && _sortedRanges[i].endExclusive <= other.start)
        {
            i++;
        }
        return i < _sortedRanges.size() && _sortedRanges[i].start < other.endExclusive;
    }

    // 对位 intersectWithRange(other)（offsetRange.ts:271）。
    OffsetRangeSet intersectWithRange(const OffsetRange &other) const
    {
        OffsetRangeSet result;
        for (const OffsetRange &range : _sortedRanges)
        {
            std::optional<OffsetRange> intersection = range.intersect(other);
            if (intersection)
            {
                result.addRange(*intersection);
            }
        }
        return result;
    }

    // 对位 intersectWithRangeLength(other)（offsetRange.ts:281）。
    int intersectWithRangeLength(const OffsetRange &other) const
    {
        OffsetRangeSet s = intersectWithRange(other);
        return s.length();
    }

    // 对位 get length（offsetRange.ts:285）：总长度。
    int length() const
    {
        int total = 0;
        for (const OffsetRange &r : _sortedRanges)
        {
            total += r.length();
        }
        return total;
    }

private:
    std::vector<OffsetRange> _sortedRanges;
};

} // namespace nextpilot::plotscope::editor::core
