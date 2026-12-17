// 对位基准 1.148.0 src/vs/base/common/arrays.ts（逐成员移植，方法面全量，带基准行号）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// C++ 承载差异（不改变基准语义）：
//   - `T | undefined` → `const T *`（nullptr 表示 undefined）或 `std::optional<T>`（返回值位置）。
//   - `T | T[]` 的重载 → 两个重载：单个元素与整组元素。
//   - `ReadonlyArray<T>` → `const std::vector<T> &`。
//   - 生成器 groupAdjacentBy（惰性 yield）→ 返回分组结果（即时分组）。
//   - `{ [key: string]: R }`（Object.create(null)）→ `std::map<QString, R>`。
//   - Set<R> 的去重键 → `std::set<R>`，键类型需可比较。
//   - Promise 版 topAsync / findAsync → std::future，并发语义照基准（findAsync 不提前返回）。
//   - 默认参数引用另一参数（`itemEquals = (a,b) => a === b`）→ 重载承载。
#pragma once

#include "base/common/cancellation.h"
#include "base/common/errors.h"
#include "base/common/sequence.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <future>
#include <map>
#include <memory>
#include <optional>
#include <queue>
#include <random>
#include <set>
#include <type_traits>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::foundation {

namespace detail {
// TS 比较器是三态（负 / 0 / 正，如 numberComparator = a - b），std::sort 系列要求 bool less：
// 直接传三态 int 时"非零即 true"，comp(a, b) 与 comp(b, a) 可同时为 true，违反严格弱序，
// std::sort 产生未定义行为（排序结果错乱）。此处统一适配：compare < 0 即 less。
template <typename F> struct TsLess
{
    F compare;
    template <typename A, typename B> bool operator()(const A &a, const B &b) const { return compare(a, b) < 0; }
};
} // namespace detail

// 对位 tail(arr)（arrays.ts:20）：返回 [除末元素外的全部, 末元素]；空数组抛错。
template <typename T> inline std::pair<std::vector<T>, T> tail(const std::vector<T> &arr)
{
    if (arr.empty())
    {
        throw Error(QStringLiteral("Invalid tail call"));
    }
    return {std::vector<T>(arr.begin(), arr.end() - 1), arr.back()};
}

// 对位 equals(one, other, itemEquals = a===b)（arrays.ts:28）：按项比较；同一对象相等、任一未给不相等。
// 承载：两个参数都可为 undefined，故用指针；`one === other` 对位为指针相等。
template <typename T, typename F>
inline bool equals(const std::vector<T> *one, const std::vector<T> *other, F itemEquals)
{
    if (one == other)
    {
        return true;
    }
    if (!one || !other)
    {
        return false;
    }
    if (one->size() != other->size())
    {
        return false;
    }
    for (size_t i = 0; i < one->size(); i++)
    {
        if (!itemEquals((*one)[i], (*other)[i]))
        {
            return false;
        }
    }
    return true;
}

template <typename T> inline bool equals(const std::vector<T> *one, const std::vector<T> *other)
{
    return equals<T, std::function<bool(const T &, const T &)>>(one, other,
                                                                [](const T &a, const T &b) { return a == b; });
}

// 对位 removeFastWithoutKeepingOrder(array, index)（arrays.ts:54）：用末元素顶替被删元素。
template <typename T> inline void removeFastWithoutKeepingOrder(std::vector<T> &array, size_t index)
{
    const size_t last = array.size() - 1;
    if (index < last)
    {
        array[index] = array[last];
    }
    array.pop_back();
}

// 对位 binarySearch2(length, compareToKey)（arrays.ts:92）：找不到时返回 -(插入点 + 1)。
template <typename F> inline int binarySearch2(int length, F compareToKey)
{
    int low = 0;
    int high = length - 1;

    while (low <= high)
    {
        const int mid = (low + high) / 2;
        const int comp = compareToKey(mid);
        if (comp < 0)
        {
            low = mid + 1;
        }
        else if (comp > 0)
        {
            high = mid - 1;
        }
        else
        {
            return mid;
        }
    }
    return -(low + 1);
}

// 对位 binarySearch(array, key, comparator)（arrays.ts:73）。
template <typename T, typename F> inline int binarySearch(const std::vector<T> &array, const T &key, F comparator)
{
    return binarySearch2(static_cast<int>(array.size()),
                         [&array, &key, &comparator](int i) { return comparator(array[static_cast<size_t>(i)], key); });
}

// 对位 quickSelect(nth, data, compare)（arrays.ts:122）：quickselect 取第 nth 小元素。
// 基准用 Math.random 取枢轴；C++ 用 std::mt19937 均匀取值（同为随机枢轴，复杂度特性一致）。
template <typename T, typename F> inline T quickSelect(int nth, const std::vector<T> &data, F compare)
{
    if (nth < 0 || nth >= static_cast<int>(data.size()))
    {
        throw Error(QStringLiteral("invalid index"));
    }

    thread_local std::mt19937 engine{std::random_device{}()};
    std::uniform_int_distribution<size_t> pick(0, data.size() - 1);
    const T pivotValue = data[pick(engine)];

    std::vector<T> lower;
    std::vector<T> higher;
    std::vector<T> pivots;

    for (const auto &value : data)
    {
        const int val = compare(value, pivotValue);
        if (val < 0)
        {
            lower.push_back(value);
        }
        else if (val > 0)
        {
            higher.push_back(value);
        }
        else
        {
            pivots.push_back(value);
        }
    }

    if (nth < static_cast<int>(lower.size()))
    {
        return quickSelect(nth, lower, compare);
    }
    else if (nth < static_cast<int>(lower.size() + pivots.size()))
    {
        return pivots.front();
    }
    return quickSelect(nth - static_cast<int>(lower.size() + pivots.size()), higher, compare);
}

// 对位 groupBy(data, compare)（arrays.ts:155）：排序后把相等项归组，组间有序。
template <typename T, typename F> inline std::vector<std::vector<T>> groupBy(const std::vector<T> &data, F compare)
{
    std::vector<T> sorted = data;
    std::sort(sorted.begin(), sorted.end(), detail::TsLess<F>{compare});

    std::vector<std::vector<T>> result;
    for (const auto &element : sorted)
    {
        if (result.empty() || compare(result.back().front(), element) != 0)
        {
            result.push_back(std::vector<T>{element});
        }
        else
        {
            result.back().push_back(element);
        }
    }
    return result;
}

// 对位 groupAdjacentBy(items, shouldBeGrouped)（arrays.ts:174）：把连续满足条件的项分成非空组，保持顺序。
// 承载：基准是惰性生成器，C++ 返回即时分组结果。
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

// 对位 forEachAdjacent(arr, f)（arrays.ts:193）：遍历 n+1 个相邻槽位，两端各缺一个邻居。
template <typename T, typename F> inline void forEachAdjacent(const std::vector<T> &arr, F f)
{
    for (size_t i = 0; i <= arr.size(); i++)
    {
        const T *item1 = i == 0 ? nullptr : &arr[i - 1];
        const T *item2 = i == arr.size() ? nullptr : &arr[i];
        f(item1, item2);
    }
}

// 对位 forEachWithNeighbors(arr, f)（arrays.ts:199）：遍历每个元素及其前后邻居。
template <typename T, typename F> inline void forEachWithNeighbors(const std::vector<T> &arr, F f)
{
    for (size_t i = 0; i < arr.size(); i++)
    {
        const T *before = i == 0 ? nullptr : &arr[i - 1];
        const T *after = i + 1 == arr.size() ? nullptr : &arr[i + 1];
        f(before, arr[i], after);
    }
}

// 对位 concatArrays(...arrays)（arrays.ts:205）：把多组合并成一组。
template <typename T> inline std::vector<T> concatArrays(std::initializer_list<std::vector<T>> arrays)
{
    std::vector<T> result;
    for (const auto &array : arrays)
    {
        result.insert(result.end(), array.begin(), array.end());
    }
    return result;
}

// 对位 sortedDiff(before, after, compare)（arrays.ts:217）：两个有序数组的 splice 差集。
template <typename T, typename F>
inline std::vector<ISplice<T>> sortedDiff(const std::vector<T> &before, const std::vector<T> &after, F compare)
{
    std::vector<ISplice<T>> result;

    auto pushSplice = [&result](int start, int deleteCount, const std::vector<T> &toInsert) {
        if (deleteCount == 0 && toInsert.empty())
        {
            return;
        }
        if (!result.empty() && result.back().start + result.back().deleteCount == start)
        {
            result.back().deleteCount += deleteCount;
            result.back().toInsert.insert(result.back().toInsert.end(), toInsert.begin(), toInsert.end());
        }
        else
        {
            result.push_back(ISplice<T>{start, deleteCount, toInsert});
        }
    };

    size_t beforeIdx = 0;
    size_t afterIdx = 0;

    while (true)
    {
        if (beforeIdx == before.size())
        {
            pushSplice(static_cast<int>(beforeIdx), 0,
                       std::vector<T>(after.begin() + static_cast<long>(afterIdx), after.end()));
            break;
        }
        if (afterIdx == after.size())
        {
            pushSplice(static_cast<int>(beforeIdx), static_cast<int>(before.size() - beforeIdx), {});
            break;
        }

        const int n = compare(before[beforeIdx], after[afterIdx]);
        if (n == 0)
        {
            beforeIdx += 1;
            afterIdx += 1;
        }
        else if (n < 0)
        {
            pushSplice(static_cast<int>(beforeIdx), 1, {});
            beforeIdx += 1;
        }
        else
        {
            pushSplice(static_cast<int>(beforeIdx), 0, std::vector<T>{after[afterIdx]});
            afterIdx += 1;
        }
    }

    return result;
}

// 对位 delta(before, after, compare)（arrays.ts:273）：两个有序数组的移除集与新增集。
template <typename T> struct Delta
{
    std::vector<T> removed;
    std::vector<T> added;
};

template <typename T, typename F>
inline Delta<T> delta(const std::vector<T> &before, const std::vector<T> &after, F compare)
{
    const auto splices = sortedDiff(before, after, compare);
    Delta<T> result;

    for (const auto &splice : splices)
    {
        const auto from = before.begin() + splice.start;
        const auto to = from + splice.deleteCount;
        result.removed.insert(result.removed.end(), from, to);
        result.added.insert(result.added.end(), splice.toInsert.begin(), splice.toInsert.end());
    }

    return result;
}

// 对位 topStep(array, compare, result, i, m)（arrays.ts:342）：把 [i, m) 逐个插入已排序的 result。
template <typename T, typename F>
inline void topStep(const std::vector<T> &array, F compare, std::vector<T> &result, size_t i, size_t m)
{
    for (size_t n = result.size(); i < m; i++)
    {
        const T &element = array[i];
        if (compare(element, result[n - 1]) < 0)
        {
            result.pop_back();
            // 对位 arrays.ts:347 调 arraysFind.ts:100 findFirstIdxMonotonousOrArrLen(result, e => compare(element, e) < 0)。
            // 基准两文件循环 import；C++ 头文件不能互相先声明再实例化，故在调用点内联同一二分。
            size_t low = 0;
            size_t high = result.size();
            while (low < high)
            {
                const size_t mid = low + (high - low) / 2;
                if (compare(element, result[mid]) < 0)
                {
                    high = mid;
                }
                else
                {
                    low = mid + 1;
                }
            }
            result.insert(result.begin() + static_cast<long>(low), element);
        }
    }
}

// 对位 top(array, compare, n)（arrays.ts:296）：取排序后前 n 个，比整表排序快。
template <typename T, typename F> inline std::vector<T> top(const std::vector<T> &array, F compare, size_t n)
{
    if (n == 0)
    {
        return {};
    }
    std::vector<T> result(array.begin(), array.begin() + static_cast<long>(std::min(n, array.size())));
    std::sort(result.begin(), result.end(), detail::TsLess<F>{compare});
    topStep(array, compare, result, n, array.size());
    return result;
}

// 对位 topAsync(array, compare, n, batch, token?)（arrays.ts:318）：分批推进的 top，批次间让出执行权。
// 承载：Promise → std::future；批次间 sleep(0) 让出线程还是由调用方决定，此处只在批次边界检查取消。
template <typename T, typename F>
inline std::future<std::vector<T>> topAsync(std::vector<T> array, F compare, size_t n, size_t batch,
                                            const CancellationToken *token = nullptr)
{
    return std::async(std::launch::async, [array = std::move(array), compare, n, batch, token]() -> std::vector<T> {
        if (n == 0)
        {
            return {};
        }
        const size_t size = array.size();
        std::vector<T> result(array.begin(), array.begin() + static_cast<long>(std::min(n, size)));
        std::sort(result.begin(), result.end(), detail::TsLess<F>{compare});
        for (size_t i = n; i < size;)
        {
            const size_t m = std::min(i + batch, size);
            if (token && token->isCancellationRequested())
            {
                throw CancellationError();
            }
            topStep(array, compare, result, i, m);
            i = m;
        }
        return result;
    });
}

// 对位 coalesce(array)（arrays.ts:356）：去掉假值，返回新数组。
template <typename T> inline std::vector<T> coalesce(const std::vector<std::optional<T>> &array)
{
    std::vector<T> result;
    for (const auto &element : array)
    {
        if (element.has_value())
        {
            result.push_back(*element);
        }
    }
    return result;
}

// 对位 coalesceInPlace(array)（arrays.ts:363）：就地去掉假值。
template <typename T> inline void coalesceInPlace(std::vector<std::optional<T>> &array)
{
    size_t to = 0;
    for (size_t i = 0; i < array.size(); i++)
    {
        if (array[i].has_value())
        {
            array[to] = array[i];
            to += 1;
        }
    }
    array.resize(to);
}

// 对位 move(array, from, to)（arrays.ts:377）：把 from 处元素移到 to 处。
template <typename T> inline void move(std::vector<T> &array, size_t from, size_t to)
{
    const T element = array[from];
    array.erase(array.begin() + static_cast<long>(from));
    array.insert(array.begin() + static_cast<long>(to), element);
}

// 对位 isFalsyOrEmpty(obj)（arrays.ts:384）：非数组或空时为真。
// C++ 无 unknown 与真值判定：nullptr 表示「非数组」，空容器表示「空数组」。
template <typename T> inline bool isFalsyOrEmpty(const std::vector<T> *obj) { return !obj || obj->empty(); }

// 对位 isNonEmptyArray(obj)（arrays.ts:391）：是数组且至少一个元素。
template <typename T> inline bool isNonEmptyArray(const std::vector<T> *obj) { return obj && !obj->empty(); }

// 对位 distinct(array, keyFn = value => value)（arrays.ts:401）：按 keyFn 结果去重，保持首次出现顺序。
template <typename T, typename F> inline std::vector<T> distinct(const std::vector<T> &array, F keyFn)
{
    std::vector<T> result;
    std::set<std::decay_t<decltype(keyFn(array.front()))>> seen;
    for (const auto &element : array)
    {
        const auto key = keyFn(element);
        if (seen.find(key) != seen.end())
        {
            continue;
        }
        seen.insert(key);
        result.push_back(element);
    }
    return result;
}

template <typename T> inline std::vector<T> distinct(const std::vector<T> &array)
{
    return distinct<T, std::function<T(const T &)>>(array, [](const T &value) { return value; });
}

// 对位 uniqueFilter(keyFn)（arrays.ts:414）：返回带记忆的去重谓词。
template <typename T, typename R, typename F> inline std::function<bool(const T &)> uniqueFilter(F keyFn)
{
    auto seen = std::make_shared<std::set<R>>();
    return [seen, keyFn](const T &element) {
        const R key = keyFn(element);
        if (seen->find(key) != seen->end())
        {
            return false;
        }
        seen->insert(key);
        return true;
    };
}

// 对位 commonPrefixLength(one, other, equals = a===b)（arrays.ts:429）：两数组的公共前缀长度。
template <typename T, typename F>
inline size_t commonPrefixLength(const std::vector<T> &one, const std::vector<T> &other, F equalsFn)
{
    size_t result = 0;
    const size_t len = std::min(one.size(), other.size());
    for (size_t i = 0; i < len && equalsFn(one[i], other[i]); i++)
    {
        result++;
    }
    return result;
}

template <typename T> inline size_t commonPrefixLength(const std::vector<T> &one, const std::vector<T> &other)
{
    return commonPrefixLength<T, std::function<bool(const T &, const T &)>>(
        one, other, [](const T &a, const T &b) { return a == b; });
}

// 对位 range(to) / range(from, to)（arrays.ts:439）：按升降序生成整数序列。
inline std::vector<int> range(int from, int to)
{
    std::vector<int> result;
    if (from <= to)
    {
        for (int i = from; i < to; i++)
        {
            result.push_back(i);
        }
    }
    else
    {
        for (int i = from; i > to; i--)
        {
            result.push_back(i);
        }
    }
    return result;
}

inline std::vector<int> range(int to) { return range(0, to); }

// 对位 index(array, indexer) / index(array, indexer, mapper)（arrays.ts:466）：按 key 建索引表。
template <typename T, typename F> inline std::map<QString, T> index(const std::vector<T> &array, F indexer)
{
    std::map<QString, T> result;
    for (const auto &element : array)
    {
        result[indexer(element)] = element;
    }
    return result;
}

template <typename T, typename R, typename F, typename M>
inline std::map<QString, R> index(const std::vector<T> &array, F indexer, M mapper)
{
    std::map<QString, R> result;
    for (const auto &element : array)
    {
        result[indexer(element)] = mapper(element);
    }
    return result;
}

// 对位 remove(array, element)（arrays.ts:492）：删掉首个相等元素并返回它，未找到回 undefined。
// 基准 insert 先于 remove 定义（TS 函数提升），二者互调，故此处先声明。
template <typename T> inline std::optional<T> remove(std::vector<T> &array, const T &element);

// 对位 insert(array, element)（arrays.ts:481）：插入并返回撤销函数。
// 承载：基准闭包持有数组；C++ 以引用捕获，调用方需保证数组活到撤销函数调用为止。
template <typename T> inline std::function<void()> insert(std::vector<T> &array, const T &element)
{
    array.push_back(element);
    return [&array, element]() { remove(array, element); };
}

template <typename T> inline std::optional<T> remove(std::vector<T> &array, const T &element)
{
    const auto it = std::find(array.begin(), array.end(), element);
    if (it != array.end())
    {
        array.erase(it);
        return element;
    }
    return std::nullopt;
}

// 对位 arrayInsert(target, insertIndex, insertArr)（arrays.ts:507）：返回插入后的新数组。
template <typename T>
inline std::vector<T> arrayInsert(const std::vector<T> &target, size_t insertIndex, const std::vector<T> &insertArr)
{
    std::vector<T> result(target.begin(), target.begin() + static_cast<long>(insertIndex));
    result.insert(result.end(), insertArr.begin(), insertArr.end());
    result.insert(result.end(), target.begin() + static_cast<long>(insertIndex), target.end());
    return result;
}

// 对位 shuffle(array, _seed?)（arrays.ts:516）：Fisher-Yates 洗牌；给了种子就用基准的 sin 伪随机序列。
template <typename T> inline void shuffle(std::vector<T> &array, std::optional<double> seed = std::nullopt)
{
    std::function<double()> rand;
    if (seed.has_value())
    {
        auto state = std::make_shared<double>(*seed);
        rand = [state]() {
            const double x = std::sin((*state)++) * 179426549.0; // 丢掉高位，减小偏差（同基准注释）
            return x - std::floor(x);
        };
    }
    else
    {
        auto engine = std::make_shared<std::mt19937>(std::random_device{}());
        rand = [engine]() { return std::uniform_real_distribution<double>(0.0, 1.0)(*engine); };
    }

    for (size_t i = array.size() - 1; i > 0; i -= 1)
    {
        const size_t j = static_cast<size_t>(std::floor(rand() * static_cast<double>(i + 1)));
        std::swap(array[i], array[j]);
    }
}

// 对位 pushToStart(arr, value)（arrays.ts:542）：元素存在时提到队首。
template <typename T> inline void pushToStart(std::vector<T> &arr, const T &value)
{
    const auto it = std::find(arr.begin(), arr.end(), value);
    if (it != arr.end())
    {
        arr.erase(it);
        arr.insert(arr.begin(), value);
    }
}

// 对位 pushToEnd(arr, value)（arrays.ts:554）：元素存在时挪到队尾。
template <typename T> inline void pushToEnd(std::vector<T> &arr, const T &value)
{
    const auto it = std::find(arr.begin(), arr.end(), value);
    if (it != arr.end())
    {
        arr.erase(it);
        arr.push_back(value);
    }
}

// 对位 pushMany(arr, items)（arrays.ts:563）。
template <typename T> inline void pushMany(std::vector<T> &arr, const std::vector<T> &items)
{
    arr.insert(arr.end(), items.begin(), items.end());
}

// 对位 mapArrayOrNot(items, fn)（arrays.ts:569）：单个或整组都套同一个变换。
// 承载：返回类型由 fn 的返回类型推出（基准靠 TS 重载，C++ 用 decltype）。
template <typename T, typename F>
inline auto mapArrayOrNot(const std::vector<T> &items, F fn)
    -> std::vector<std::decay_t<decltype(fn(std::declval<T>()))>>
{
    std::vector<std::decay_t<decltype(fn(std::declval<T>()))>> result;
    result.reserve(items.size());
    for (const auto &item : items)
    {
        result.push_back(fn(item));
    }
    return result;
}

template <typename T, typename F> inline auto mapArrayOrNot(const T &item, F fn) -> decltype(fn(item))
{
    return fn(item);
}

// 对位 mapFilter(array, fn)（arrays.ts:575）：映射并丢掉 undefined 结果。
template <typename T, typename U, typename F> inline std::vector<U> mapFilter(const std::vector<T> &array, F fn)
{
    std::vector<U> result;
    for (const auto &item : array)
    {
        const std::optional<U> mapped = fn(item);
        if (mapped.has_value())
        {
            result.push_back(*mapped);
        }
    }
    return result;
}

// 对位 withoutDuplicates(array)（arrays.ts:586）：整值去重。
template <typename T> inline std::vector<T> withoutDuplicates(const std::vector<T> &array)
{
    const std::set<T> s(array.begin(), array.end());
    return std::vector<T>(s.begin(), s.end());
}

// 对位 asArray(x)（arrays.ts:591）：单个值包成一组，整组原样返回。
template <typename T> inline std::vector<T> asArray(const T &x) { return std::vector<T>{x}; }
template <typename T> inline const std::vector<T> &asArray(const std::vector<T> &x) { return x; }

// 对位 getRandomElement(arr)（arrays.ts:597）：随机取一个，空数组回 undefined。
template <typename T> inline std::optional<T> getRandomElement(const std::vector<T> &arr)
{
    if (arr.empty())
    {
        return std::nullopt;
    }
    thread_local std::mt19937 engine{std::random_device{}()};
    std::uniform_int_distribution<size_t> pick(0, arr.size() - 1);
    return arr[pick(engine)];
}

// 对位 getActualStartIndex(array, start)（arrays.ts:648）：与原生 splice/slice 同口径的起点归一。
template <typename T> inline int getActualStartIndex(const std::vector<T> &array, int start)
{
    const int size = static_cast<int>(array.size());
    return start < 0 ? std::max(start + size, 0) : std::min(start, size);
}

// 对位 insertInto(array, start, newItems)（arrays.ts:607）：在 start 处插入若干元素。
template <typename T> inline void insertInto(std::vector<T> &array, int start, const std::vector<T> &newItems)
{
    const int startIdx = getActualStartIndex(array, start);
    array.insert(array.begin() + startIdx, newItems.begin(), newItems.end());
}

// 对位 splice(array, start, deleteCount, newItems)（arrays.ts:630）：删除并插入，返回被删元素。
template <typename T>
inline std::vector<T> splice(std::vector<T> &array, int start, int deleteCount, const std::vector<T> &newItems)
{
    const int index = getActualStartIndex(array, start);
    const int removeEnd = std::min(index + std::max(deleteCount, 0), static_cast<int>(array.size()));
    std::vector<T> result(array.begin() + index, array.begin() + removeEnd);
    array.erase(array.begin() + index, array.begin() + removeEnd);
    insertInto(array, index, newItems);
    return result;
}

// 对位 CompareResult（arrays.ts:660）：比较结果的取值与判定，负=小于、0=等于、正=大于。
namespace CompareResult {
constexpr int lessThan = -1;                // arrays.ts:680
constexpr int neitherLessOrGreaterThan = 0; // arrays.ts:681
constexpr int greaterThan = 1;              // arrays.ts:679

inline bool isLessThan(int result) { return result < 0; }                  // arrays.ts:663
inline bool isLessThanOrEqual(int result) { return result <= 0; }          // arrays.ts:667
inline bool isGreaterThan(int result) { return result > 0; }               // arrays.ts:671
inline bool isNeitherLessOrGreaterThan(int result) { return result == 0; } // arrays.ts:675
} // namespace CompareResult

// 对位 Comparator<T>（arrays.ts:689）：在有 Total order <= 的前提下比较两个 T。
template <typename T> using Comparator = std::function<int(const T &a, const T &b)>;

// 对位 compareBy(selector, comparator)（arrays.ts:691）。
template <typename TItem, typename TCompareBy, typename S, typename C>
inline Comparator<TItem> compareBy(S selector, C comparator)
{
    return [selector, comparator](const TItem &a, const TItem &b) { return comparator(selector(a), selector(b)); };
}

// 对位 tieBreakComparators(...comparators)（arrays.ts:695）：按序比较，首个非 0 结果为准。
template <typename TItem> inline Comparator<TItem> tieBreakComparators()
{
    return [](const TItem &, const TItem &) { return CompareResult::neitherLessOrGreaterThan; };
}

template <typename TItem, typename First, typename... Rest>
inline Comparator<TItem> tieBreakComparators(First first, Rest... rest)
{
    const Comparator<TItem> tailComparators = tieBreakComparators<TItem>(rest...);
    return [first, tailComparators](const TItem &item1, const TItem &item2) {
        const int result = first(item1, item2);
        if (!CompareResult::isNeitherLessOrGreaterThan(result))
        {
            return result;
        }
        return tailComparators(item1, item2);
    };
}

// 对位 numberComparator（arrays.ts:710）：数字自然序。
inline int numberComparator(const int &a, const int &b) { return a - b; }

// 对位 booleanComparator（arrays.ts:712）：false 先于 true。
inline int booleanComparator(const bool &a, const bool &b) { return numberComparator(a ? 1 : 0, b ? 1 : 0); }

// 对位 reverseOrder(comparator)（arrays.ts:714）。
template <typename TItem> inline Comparator<TItem> reverseOrder(const Comparator<TItem> &comparator)
{
    return [comparator](const TItem &a, const TItem &b) { return -comparator(a, b); };
}

// 对位 compareUndefinedSmallest(comparator)（arrays.ts:722）：undefined 视为最小。
template <typename T> inline Comparator<std::optional<T>> compareUndefinedSmallest(const Comparator<T> &comparator)
{
    return [comparator](const std::optional<T> &a, const std::optional<T> &b) {
        if (!a.has_value())
        {
            return b.has_value() ? CompareResult::lessThan : CompareResult::neitherLessOrGreaterThan;
        }
        if (!b.has_value())
        {
            return CompareResult::greaterThan;
        }
        return comparator(*a, *b);
    };
}

// 对位 ArrayQueue<T>（arrays.ts:734）：共享底层数组的队列视图，取用与消费都是 O(1)。
template <typename T> class ArrayQueue
{
public:
    explicit ArrayQueue(const std::vector<T> &items) : m_items(items), m_lastIdx(static_cast<long>(items.size()) - 1) {}

    size_t length() const { return static_cast<size_t>(m_lastIdx - m_firstIdx + 1); } // arrays.ts:747

    // 从队首连续消费满足谓词的元素；一个都没消费回 undefined（arrays.ts:755）。
    std::optional<std::vector<T>> takeWhile(std::function<bool(const T &)> predicate)
    {
        long startIdx = m_firstIdx;
        while (startIdx <= m_lastIdx && predicate(m_items[static_cast<size_t>(startIdx)]))
        {
            startIdx++;
        }
        std::optional<std::vector<T>> result;
        if (startIdx != m_firstIdx)
        {
            result = std::vector<T>(m_items.begin() + m_firstIdx, m_items.begin() + startIdx);
        }
        m_firstIdx = startIdx;
        return result;
    }

    // 从队尾连续消费满足谓词的元素，结果保持底层数组顺序（arrays.ts:773）。
    std::optional<std::vector<T>> takeFromEndWhile(std::function<bool(const T &)> predicate)
    {
        long endIdx = m_lastIdx;
        while (endIdx >= m_firstIdx && predicate(m_items[static_cast<size_t>(endIdx)]))
        {
            endIdx--;
        }
        std::optional<std::vector<T>> result;
        if (endIdx != m_lastIdx)
        {
            result = std::vector<T>(m_items.begin() + endIdx + 1, m_items.begin() + m_lastIdx + 1);
        }
        m_lastIdx = endIdx;
        return result;
    }

    std::optional<T> peek() const // arrays.ts:786
    {
        if (length() == 0)
        {
            return std::nullopt;
        }
        return m_items[static_cast<size_t>(m_firstIdx)];
    }

    std::optional<T> peekLast() const // arrays.ts:793
    {
        if (length() == 0)
        {
            return std::nullopt;
        }
        return m_items[static_cast<size_t>(m_lastIdx)];
    }

    std::optional<T> dequeue() // arrays.ts:800
    {
        if (length() == 0)
        {
            return std::nullopt;
        }
        const std::optional<T> result = m_items[static_cast<size_t>(m_firstIdx)];
        m_firstIdx++;
        return result;
    }

    std::optional<T> removeLast() // arrays.ts:806
    {
        if (length() == 0)
        {
            return std::nullopt;
        }
        const std::optional<T> result = m_items[static_cast<size_t>(m_lastIdx)];
        m_lastIdx--;
        return result;
    }

    std::vector<T> takeCount(size_t count) // arrays.ts:812
    {
        const long to = std::min(m_firstIdx + static_cast<long>(count), m_lastIdx + 1);
        std::vector<T> result;
        if (to > m_firstIdx)
        {
            result.assign(m_items.begin() + m_firstIdx, m_items.begin() + to);
        }
        m_firstIdx += static_cast<long>(count);
        return result;
    }

private:
    std::vector<T> m_items; // 对位 items
    long m_firstIdx = 0;    // 对位 firstIdx
    long m_lastIdx;         // 对位 lastIdx
};

// 对位 CallbackIterable<T>（arrays.ts:822）：比迭代器与数组更省内存的惰性数据。
// 承载：`iterate(callback)` 回调返回 false 时停止（同基准）。
template <typename T> class CallbackIterable
{
public:
    using Iterate = std::function<void(const std::function<bool(const T &)> &)>;

    // 对位 static readonly empty（arrays.ts:823）。
    static const CallbackIterable<T> &empty()
    {
        static const CallbackIterable<T> instance([](const std::function<bool(const T &)> &) {});
        return instance;
    }

    explicit CallbackIterable(Iterate iterate) : m_iterate(std::move(iterate)) {} // arrays.ts:825

    void forEach(const std::function<void(const T &)> &handler) const // arrays.ts:834
    {
        m_iterate([&handler](const T &item) {
            handler(item);
            return true;
        });
    }

    std::vector<T> toArray() const // arrays.ts:838
    {
        std::vector<T> result;
        m_iterate([&result](const T &item) {
            result.push_back(item);
            return true;
        });
        return result;
    }

    CallbackIterable<T> filter(const std::function<bool(const T &)> &predicate) const // arrays.ts:844
    {
        const Iterate source = m_iterate;
        return CallbackIterable<T>([source, predicate](const std::function<bool(const T &)> &cb) {
            source([&cb, &predicate](const T &item) { return predicate(item) ? cb(item) : true; });
        });
    }

    template <typename TResult>
    CallbackIterable<TResult> map(const std::function<TResult(const T &)> &mapFn) const // arrays.ts:848
    {
        const Iterate source = m_iterate;
        return CallbackIterable<TResult>([source, mapFn](const std::function<bool(const TResult &)> &cb) {
            source([&cb, &mapFn](const T &item) { return cb(mapFn(item)); });
        });
    }

    bool some(const std::function<bool(const T &)> &predicate) const // arrays.ts:852
    {
        bool result = false;
        m_iterate([&result, &predicate](const T &item) {
            result = predicate(item);
            return !result;
        });
        return result;
    }

    std::optional<T> findFirst(const std::function<bool(const T &)> &predicate) const // arrays.ts:858
    {
        std::optional<T> result;
        m_iterate([&result, &predicate](const T &item) {
            if (predicate(item))
            {
                result = item;
                return false;
            }
            return true;
        });
        return result;
    }

    std::optional<T> findLast(const std::function<bool(const T &)> &predicate) const // arrays.ts:870
    {
        std::optional<T> result;
        m_iterate([&result, &predicate](const T &item) {
            if (predicate(item))
            {
                result = item;
            }
            return true;
        });
        return result;
    }

    std::optional<T> findLastMaxBy(const Comparator<T> &comparator) const // arrays.ts:881
    {
        std::optional<T> result;
        bool first = true;
        m_iterate([&result, &comparator, &first](const T &item) {
            if (first || CompareResult::isGreaterThan(comparator(item, *result)))
            {
                first = false;
                result = item;
            }
            return true;
        });
        return result;
    }

private:
    Iterate m_iterate; // 对位 iterate
};

// 对位 Permutation（arrays.ts:898）：数组元素的重排。
class Permutation
{
public:
    explicit Permutation(std::vector<size_t> indexMap) : m_indexMap(std::move(indexMap)) {}

    // 对位 createSortPermutation(arr, compareFn)（arrays.ts:904）：按比较器排序所需的重排。
    template <typename T, typename F> static Permutation createSortPermutation(const std::vector<T> &arr, F compareFn)
    {
        std::vector<size_t> sortIndices(arr.size());
        for (size_t i = 0; i < arr.size(); i++)
        {
            sortIndices[i] = i;
        }
        std::stable_sort(sortIndices.begin(), sortIndices.end(),
                         [&arr, &compareFn](size_t a, size_t b) { return compareFn(arr[a], arr[b]) < 0; });
        return Permutation(sortIndices);
    }

    // 对位 apply(arr)（arrays.ts:912）：按本重排返回新数组。
    template <typename T> std::vector<T> apply(const std::vector<T> &arr) const
    {
        std::vector<T> result;
        result.reserve(arr.size());
        for (size_t i = 0; i < m_indexMap.size(); i++)
        {
            result.push_back(arr[m_indexMap[i]]);
        }
        return result;
    }

    // 对位 inverse()（arrays.ts:919）：抵消本重排的重排。
    Permutation inverse() const
    {
        std::vector<size_t> inverseIndexMap = m_indexMap;
        for (size_t i = 0; i < m_indexMap.size(); i++)
        {
            inverseIndexMap[m_indexMap[i]] = i;
        }
        return Permutation(inverseIndexMap);
    }

private:
    std::vector<size_t> m_indexMap; // 对位 _indexMap
};

// 对位 findAsync(array, predicate)（arrays.ts:935）：首个满足的元素；不提前返回，等全部谓词完成。
// 承载：Promise.all → 逐个 std::async 并发执行后统一取结果。
template <typename T>
inline std::optional<T> findAsync(const std::vector<T> &array,
                                  std::function<std::future<bool>(const T &, size_t)> predicate)
{
    std::vector<std::future<bool>> pending;
    pending.reserve(array.size());
    for (size_t i = 0; i < array.size(); i++)
    {
        pending.push_back(predicate(array[i], i));
    }
    for (size_t i = 0; i < pending.size(); i++)
    {
        if (pending[i].get())
        {
            return array[i];
        }
    }
    return std::nullopt;
}

// 对位 sum(array)（arrays.ts:943）。
inline int sum(const std::vector<int> &array)
{
    int acc = 0;
    for (const auto &value : array)
    {
        acc += value;
    }
    return acc;
}

// 对位 sumBy(array, selector)（arrays.ts:947）。
template <typename T, typename F> inline int sumBy(const std::vector<T> &array, F selector)
{
    int acc = 0;
    for (const auto &value : array)
    {
        acc += selector(value);
    }
    return acc;
}

} // namespace nextpilot::plotscope::foundation
