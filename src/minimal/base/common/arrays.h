// 对位基准 1.148.0 src/vs/base/common/arrays.ts（本次承载 E0 组③所需子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <functional>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位基准 arrays.ts:20 CompareResult 与 :689 Comparator：比较器定义 T 上的全序 <=。
// C++ 承载：CompareResult 归一为 int（负=小于、0=等于、正=大于），比较器用 std::function。
template <typename T> using Comparator = std::function<int(const T &a, const T &b)>;

// 对位基准 arrays.ts:28 equals(one, other, itemEquals = a===b)：按项比较两数组。
// 载体差异：TS 的 undefined 实参 → C++ 用指针可选承载（nullptr 表示基准 undefined）。
template <typename T, typename F = std::function<bool(const T &, const T &)>>
inline bool arrayEquals(const std::vector<T> &one, const std::vector<T> *other, F itemEquals = [](const T &a, const T &b)
                        { return a == b; })
{
    if (!other)
    {
        return false;
    }
    if (one.size() != other->size())
    {
        return false;
    }
    for (size_t i = 0; i < one.size(); i++)
    {
        if (!itemEquals(one[i], (*other)[i]))
        {
            return false;
        }
    }
    return true;
}

// 对位基准 arrays.ts:691 compareBy(selector, comparator)：按选择子派生比较器。
template <typename TItem, typename TCompareBy>
inline Comparator<TItem> compareBy(const std::function<TCompareBy(const TItem &)> &selector,
                                   const std::function<int(const TCompareBy &, const TCompareBy &)> &comparator)
{
    return [selector, comparator](const TItem &a, const TItem &b) { return comparator(selector(a), selector(b)); };
}

// 对位基准 arrays.ts:710 numberComparator：数字自然序（a - b）。
inline int numberComparator(const int &a, const int &b) { return a - b; }

// 对位基准 arrays.ts:717 reverseOrder(comparator)：反转比较器。
template <typename TItem> inline Comparator<TItem> reverseOrder(const Comparator<TItem> &comparator)
{
    return [comparator](const TItem &a, const TItem &b) { return -comparator(a, b); };
}

// 对位基准 arrays.ts:947 sumBy(array, selector)：按选择子求和。
template <typename T, typename F> inline int sumBy(const std::vector<T> &array, F selector)
{
    int acc = 0;
    for (const auto &value : array)
    {
        acc += selector(value);
    }
    return acc;
}

// 对位基准 arrays.ts:174 groupAdjacentBy(items, shouldBeGrouped)：把连续满足 shouldBeGrouped
// 的项分成非空组并保持顺序。载体差异：TS 生成器（惰性 yield）→ C++ 返回组向量（即时分组）。
template <typename T, typename F>
inline std::vector<std::vector<T>> groupAdjacentBy(const std::vector<T> &items, F shouldBeGrouped)
{
    std::vector<std::vector<T>> groups;
    bool hasLast = false;
    for (const auto &item : items)
    {
        if (hasLast && shouldBeGrouped(groups.back().back(), item))
        {
            groups.back().push_back(item);
        }
        else
        {
            groups.emplace_back(1, item);
        }
        hasLast = true;
    }
    return groups;
}

} // namespace nextpilot::plotscope::foundation
