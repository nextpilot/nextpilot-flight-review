// 对位基准 1.148.0 src/vs/base/common/arraysFind.ts（commit 661626d0）：
// 全部导出成员按基准顺序逐函数移植，实现与基准逐句对应并带基准行号。
//
// 语言差异：
//   - 基准 `T | undefined` 返回 → C++ `std::optional<T>`；`R | undefined` → `std::optional<R>`。
//   - 基准默认参数 `fromIndex = array.length - 1` / `endIdxEx = array.length` 引用实参长度，
//     C++ 默认参数不能引用另一实参，用 -1 哨兵表示"取末尾"，进入函数体后换算（行为等价）。
//   - 基准 predicate 是函数类型，C++ 用模板参数 F 承载（可传 lambda，无 std::function 装箱）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/arrays.h" // Comparator

#include <cstddef>
#include <functional>
#include <optional>
#include <stdexcept>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 前置声明：基准 findLast / findFirst 先于被调者定义（TS 函数提升），C++ 用前向声明保持同序。
// 默认参数只能在模板首次声明处给出（重声明再给默认参数会报错），故挂在下面四处；
// 后续定义处不再重复默认参数。
template <typename T, typename F> inline int findLastIdx(const std::vector<T> &array, F predicate, int fromIndex = -1);
template <typename T, typename F> inline int findFirstIdx(const std::vector<T> &array, F predicate, int fromIndex = 0);
template <typename T, typename F>
inline int findLastIdxMonotonous(const std::vector<T> &array, F predicate, int startIdx = 0, int endIdxEx = -1);
template <typename T, typename F>
inline int findFirstIdxMonotonousOrArrLen(const std::vector<T> &array, F predicate, int startIdx = 0,
                                          int endIdxEx = -1);

// 对位 arraysFind.ts:10 findLast(array, predicate, fromIndex = array.length - 1)
template <typename T, typename F>
inline std::optional<T> findLast(const std::vector<T> &array, F predicate, int fromIndex = -1)
{
    const int idx = findLastIdx(array, predicate, fromIndex);
    if (idx == -1)
        return std::nullopt;
    return array[static_cast<std::size_t>(idx)];
}

// 对位 arraysFind.ts:18 findLastIdx(array, predicate, fromIndex = array.length - 1)
template <typename T, typename F> inline int findLastIdx(const std::vector<T> &array, F predicate, int fromIndex)
{
    if (fromIndex < 0)
        fromIndex = static_cast<int>(array.size()) - 1;
    for (int i = fromIndex; i >= 0; i--)
    {
        const T &element = array[static_cast<std::size_t>(i)];
        if (predicate(element, i))
            return i;
    }
    return -1;
}

// 对位 arraysFind.ts:32 findFirst(array, predicate, fromIndex = 0)
template <typename T, typename F>
inline std::optional<T> findFirst(const std::vector<T> &array, F predicate, int fromIndex = 0)
{
    const int idx = findFirstIdx(array, predicate, fromIndex);
    if (idx == -1)
        return std::nullopt;
    return array[static_cast<std::size_t>(idx)];
}

// 对位 arraysFind.ts:40 findFirstIdx(array, predicate, fromIndex = 0)
template <typename T, typename F> inline int findFirstIdx(const std::vector<T> &array, F predicate, int fromIndex)
{
    for (int i = fromIndex; i < static_cast<int>(array.size()); i++)
    {
        const T &element = array[static_cast<std::size_t>(i)];
        if (predicate(element, i))
            return i;
    }
    return -1;
}

// 对位 arraysFind.ts:58 findLastMonotonous(array, predicate)：二分查找最后一个谓词为真的项。
// 谓词必须单调，即 `[true, ..., true, false, ..., false]`。
template <typename T, typename F> inline std::optional<T> findLastMonotonous(const std::vector<T> &array, F predicate)
{
    const int idx = findLastIdxMonotonous(array, predicate, 0, static_cast<int>(array.size()));
    if (idx == -1)
        return std::nullopt;
    return array[static_cast<std::size_t>(idx)];
}

// 对位 arraysFind.ts:69 findLastIdxMonotonous(array, predicate, startIdx = 0, endIdxEx = array.length)：
// 全部为假时返回 startIdx - 1。
template <typename T, typename F>
inline int findLastIdxMonotonous(const std::vector<T> &array, F predicate, int startIdx, int endIdxEx)
{
    if (endIdxEx < 0)
        endIdxEx = static_cast<int>(array.size());
    int i = startIdx;
    int j = endIdxEx;
    while (i < j)
    {
        const int k = (i + j) / 2;
        if (predicate(array[static_cast<std::size_t>(k)]))
            i = k + 1;
        else
            j = k;
    }
    return i - 1;
}

// 对位 arraysFind.ts:89 findFirstMonotonous(array, predicate)：二分查找第一个谓词为真的项。
template <typename T, typename F> inline std::optional<T> findFirstMonotonous(const std::vector<T> &array, F predicate)
{
    const int idx = findFirstIdxMonotonousOrArrLen(array, predicate, 0, static_cast<int>(array.size()));
    if (idx == static_cast<int>(array.size()))
        return std::nullopt;
    return array[static_cast<std::size_t>(idx)];
}

// 对位 arraysFind.ts:100 findFirstIdxMonotonousOrArrLen(array, predicate, startIdx = 0, endIdxEx = array.length)：
// 全部为假时返回 endIdxEx（即 array.length）。
template <typename T, typename F>
inline int findFirstIdxMonotonousOrArrLen(const std::vector<T> &array, F predicate, int startIdx, int endIdxEx)
{
    if (endIdxEx < 0)
        endIdxEx = static_cast<int>(array.size());
    int i = startIdx;
    int j = endIdxEx;
    while (i < j)
    {
        const int k = (i + j) / 2;
        if (predicate(array[static_cast<std::size_t>(k)]))
            j = k;
        else
            i = k + 1;
    }
    return i;
}

// 对位 arraysFind.ts:114 findFirstIdxMonotonous(array, predicate, startIdx = 0, endIdxEx = array.length)：
// 全部为假时返回 -1。
template <typename T, typename F>
inline int findFirstIdxMonotonous(const std::vector<T> &array, F predicate, int startIdx = 0, int endIdxEx = -1)
{
    const int idx = findFirstIdxMonotonousOrArrLen(array, predicate, startIdx, endIdxEx);
    if (idx == static_cast<int>(array.size()))
        return -1;
    return idx;
}

// 对位 arraysFind.ts:125 MonotonousArray<T>：在有序数组上以逐渐变弱的单调谓词反复查询时复用游标。
template <typename T> class MonotonousArray
{
public:
    static inline bool assertInvariants = false; // 对位 `public static assertInvariants = false`

    explicit MonotonousArray(const std::vector<T> &array) : m_array(array) {}

    // 对位 arraysFind.ts:138 findLastMonotonous(predicate)：后续调用的谓词必须弱于（或等于）前一个，
    // 即更多项为 true。assertInvariants 打开时校验这一不变量。
    std::optional<T> findLastMonotonous(const std::function<bool(const T &)> &predicate)
    {
        if (assertInvariants)
        {
            if (m_prevFindLastPredicate)
            {
                for (const T &item : m_array)
                {
                    if ((*m_prevFindLastPredicate)(item) && !predicate(item))
                        throw std::runtime_error("MonotonousArray: current predicate must be weaker than (or equal to) "
                                                 "the previous predicate.");
                }
            }
            m_prevFindLastPredicate = predicate;
        }

        const int idx = findLastIdxMonotonous(m_array, predicate, m_findLastMonotonousLastIdx);
        m_findLastMonotonousLastIdx = idx + 1;
        if (idx == -1)
            return std::nullopt;
        return m_array[static_cast<std::size_t>(idx)];
    }

private:
    const std::vector<T> &m_array;                                         // 对位 private readonly _array
    int m_findLastMonotonousLastIdx = 0;                                   // 对位 _findLastMonotonousLastIdx
    std::optional<std::function<bool(const T &)>> m_prevFindLastPredicate; // 对位 _prevFindLastPredicate
};

// 对位 arraysFind.ts:159 findFirstMax(array, comparator)：第一个不小于任何其它项者。
template <typename T, typename F> inline std::optional<T> findFirstMax(const std::vector<T> &array, F comparator)
{
    if (array.empty())
        return std::nullopt;

    T max = array[0];
    for (std::size_t i = 1; i < array.size(); i++)
    {
        const T &item = array[i];
        if (comparator(item, max) > 0)
            max = item;
    }
    return max;
}

// 对位 arraysFind.ts:177 findLastMax(array, comparator)：最后一个不小于任何其它项者。
template <typename T, typename F> inline std::optional<T> findLastMax(const std::vector<T> &array, F comparator)
{
    if (array.empty())
        return std::nullopt;

    T max = array[0];
    for (std::size_t i = 1; i < array.size(); i++)
    {
        const T &item = array[i];
        if (comparator(item, max) >= 0)
            max = item;
    }
    return max;
}

// 对位 arraysFind.ts:195 findFirstMin(array, comparator)：第一个不大于任何其它项者。
template <typename T, typename F> inline std::optional<T> findFirstMin(const std::vector<T> &array, F comparator)
{
    return findFirstMax(array, [&comparator](const T &a, const T &b) { return -comparator(a, b); });
}

// 对位 arraysFind.ts:199 findMaxIdx(array, comparator)：最大值下标（空数组 -1）。
template <typename T, typename F> inline int findMaxIdx(const std::vector<T> &array, F comparator)
{
    if (array.empty())
        return -1;

    std::size_t maxIdx = 0;
    for (std::size_t i = 1; i < array.size(); i++)
    {
        const T &item = array[i];
        if (comparator(item, array[maxIdx]) > 0)
            maxIdx = i;
    }
    return static_cast<int>(maxIdx);
}

// 对位 arraysFind.ts:217 mapFindFirst(items, mapFn)：返回第一个映射结果非 undefined 的值。
// C++ 约定 mapFn 返回 std::optional<R>（基准 `R | undefined`），故 R 由调用方显式给出。
template <typename R, typename T, typename F> inline std::optional<R> mapFindFirst(const std::vector<T> &items, F mapFn)
{
    for (const T &value : items)
    {
        std::optional<R> mapped = mapFn(value);
        if (mapped.has_value())
            return mapped;
    }
    return std::nullopt;
}

} // namespace nextpilot::plotscope::foundation
