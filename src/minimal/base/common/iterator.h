#pragma once

// 对位 VSCode `src/vs/base/common/iterator.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件搬运 `export namespace Iterable`（iterator.ts:8-194）里的下列成员：
//   is(:10)、empty(:15)、single(:19)、wrap(:23)、from(:31)、reverse(:35)、isEmpty(:41)、
//   first(:45)、some(:49)、every(:59)、find(:69)、filter(:81)、map(:91)、flatMap(:98)、
//   concat(:105)、reduce(:115)、length(:123)、slice(:134)、consume(:157)。
//
// 未承载（如实标注，不立空壳）：
//   - `asyncToArray`（iterator.ts:179）、`asyncToArrayFlat`（:187）：本仓尚无 `async.ts`，
//     C++17 亦无 `AsyncIterable` / `for await`，属能力缺失。
//
// 语言承载差异（如实标注）：
//   - 基准靠 generator（`function*`）返回惰性 Iterable；C++17 无 generator 语法，
//     一律用 `std::vector<T>` 立即求值承载，返回的序列与基准迭代结果一致，惰性丢失。
//   - `is<T>(thing)`（iterator.ts:10）是运行期值判定（`typeof thing[Symbol.iterator] === 'function'`）；
//     C++ 无同形态鸭子类型，用「容器重载 / 其余类型重载」承载：传 `std::vector` 为 true，传其它值为 false。
//   - `wrap<T>(iterableOrElement)`（:23）依 `is` 分派，承载走同一对重载。
//   - `from<T>(iterable | undefined | null)`（:31）用 `const std::vector<T> *` 空指针承载
//     undefined/null。
//   - `consume<T>(iterable, atMost = Number.POSITIVE_INFINITY)`（:157）返回
//     `[已消费项, 其余项]`，其余项在基准是「同一个迭代器续读」的惰性视图，此处立即求值成 vector；
//     默认参数用 `std::numeric_limits<size_t>::max()` 承载正无穷。

#include <QString>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base::Iterable {

// iterator.ts:10 `export function is<T>(thing: unknown): thing is Iterable<T>`
// 容器读数即 true，其余值走下方非容器重载为 false。
template <typename T> inline bool is(const std::vector<T> &) { return true; }

template <typename T> inline bool is(const T &) { return false; }

// iterator.ts:15 `export function empty<T = never>(): readonly never[]`
template <typename T = void> inline std::vector<T> empty() { return {}; }

// iterator.ts:19 `export function* single<T>(element: T): Iterable<T>`
template <typename T> inline std::vector<T> single(const T &element) { return {element}; }

// iterator.ts:23 `export function wrap<T>(iterableOrElement: Iterable<T> | T): Iterable<T>`
template <typename T> inline std::vector<T> wrap(const std::vector<T> &iterableOrElement) { return iterableOrElement; }

template <typename T> inline std::vector<T> wrap(const T &element) { return single(element); }

// iterator.ts:31 `export function from<T>(iterable: Iterable<T> | undefined | null): Iterable<T>`
template <typename T> inline std::vector<T> from(const std::vector<T> *iterable)
{
    return iterable ? *iterable : empty<T>();
}

// iterator.ts:35 `export function* reverse<T>(array: ReadonlyArray<T>): Iterable<T>`
template <typename T> inline std::vector<T> reverse(const std::vector<T> &array)
{
    return std::vector<T>(array.rbegin(), array.rend());
}

// iterator.ts:41 `export function isEmpty<T>(iterable: Iterable<T> | undefined | null): boolean`
template <typename T> inline bool isEmpty(const std::vector<T> *iterable) { return !iterable || iterable->empty(); }

// iterator.ts:45 `export function first<T>(iterable: Iterable<T>): T | undefined`
template <typename T> inline const T *first(const std::vector<T> &iterable)
{
    return iterable.empty() ? nullptr : &iterable.front();
}

// iterator.ts:49 `export function some<T>(iterable, predicate: (t: T, i: number) => unknown): boolean`
template <typename T, typename F> inline bool some(const std::vector<T> &iterable, F predicate)
{
    int i = 0;
    for (const T &element : iterable)
    {
        if (predicate(element, i++))
        {
            return true;
        }
    }
    return false;
}

// iterator.ts:59 `export function every<T>(iterable, predicate: (t: T, i: number) => unknown): boolean`
template <typename T, typename F> inline bool every(const std::vector<T> &iterable, F predicate)
{
    int i = 0;
    for (const T &element : iterable)
    {
        if (!predicate(element, i++))
        {
            return false;
        }
    }
    return true;
}

// iterator.ts:69 `export function find<T>(iterable, predicate): T | undefined`
template <typename T, typename F> inline const T *find(const std::vector<T> &iterable, F predicate)
{
    for (const T &element : iterable)
    {
        if (predicate(element))
        {
            return &element;
        }
    }
    return nullptr;
}

// iterator.ts:81 `export function filter<T>(iterable, predicate): Iterable<T>`
template <typename T, typename F> inline std::vector<T> filter(const std::vector<T> &iterable, F predicate)
{
    std::vector<T> result;
    for (const T &element : iterable)
    {
        if (predicate(element))
        {
            result.push_back(element);
        }
    }
    return result;
}

// iterator.ts:91 `export function* map<T, R>(iterable, fn: (t: T, index: number) => R): Iterable<R>`
template <typename R, typename T, typename F> inline std::vector<R> map(const std::vector<T> &iterable, F fn)
{
    std::vector<R> result;
    result.reserve(iterable.size());
    int index = 0;
    for (const T &element : iterable)
    {
        result.push_back(fn(element, index++));
    }
    return result;
}

// iterator.ts:98 `export function* flatMap<T, R>(iterable, fn: (t: T, index: number) => Iterable<R>): Iterable<R>`
template <typename R, typename T, typename F> inline std::vector<R> flatMap(const std::vector<T> &iterable, F fn)
{
    std::vector<R> result;
    int index = 0;
    for (const T &element : iterable)
    {
        const std::vector<R> mapped = fn(element, index++);
        result.insert(result.end(), mapped.begin(), mapped.end());
    }
    return result;
}

// iterator.ts:105 `export function* concat<T>(...iterables: (Iterable<T> | T)[]): Iterable<T>`
// 承载：变参模板，元素若本身是 vector<T> 则展开，否则按单项追加。
template <typename T> inline void concatInto(std::vector<T> &result, const std::vector<T> &item)
{
    result.insert(result.end(), item.begin(), item.end());
}

template <typename T> inline void concatInto(std::vector<T> &result, const T &item) { result.push_back(item); }

template <typename T, typename... Items> inline std::vector<T> concat(const Items &...items)
{
    std::vector<T> result;
    (concatInto(result, items), ...);
    return result;
}

// iterator.ts:115 `export function reduce<T, R>(iterable, reducer, initialValue): R`
template <typename R, typename T, typename F>
inline R reduce(const std::vector<T> &iterable, F reducer, const R &initialValue)
{
    R value = initialValue;
    for (const T &element : iterable)
    {
        value = reducer(value, element);
    }
    return value;
}

// iterator.ts:123 `export function length<T>(iterable: Iterable<T>): number`
template <typename T> inline size_t length(const std::vector<T> &iterable) { return iterable.size(); }

// iterator.ts:134 `export function* slice<T>(arr, from, to = arr.length): Iterable<T>`
template <typename T>
inline std::vector<T> slice(const std::vector<T> &arr, long long from,
                            const std::optional<long long> &to = std::optional<long long>())
{
    const long long size = static_cast<long long>(arr.size());
    long long end = to.has_value() ? *to : size;

    if (from < -size)
    {
        from = 0;
    }
    if (from < 0)
    {
        from += size;
    }

    if (end < 0)
    {
        end += size;
    }
    else if (end > size)
    {
        end = size;
    }

    std::vector<T> result;
    for (; from < end; ++from)
    {
        result.push_back(arr[static_cast<size_t>(from)]);
    }
    return result;
}

// iterator.ts:157 `export function consume<T>(iterable, atMost = Number.POSITIVE_INFINITY): [T[], Iterable<T>]`
template <typename T>
inline std::pair<std::vector<T>, std::vector<T>> consume(const std::vector<T> &iterable,
                                                         const size_t atMost = std::numeric_limits<size_t>::max())
{
    std::vector<T> consumed;

    if (atMost == 0)
    {
        return {consumed, iterable};
    }

    size_t i = 0;
    for (; i < atMost && i < iterable.size(); ++i)
    {
        consumed.push_back(iterable[i]);
    }

    if (i >= iterable.size())
    {
        return {consumed, empty<T>()};
    }

    return {consumed, std::vector<T>(iterable.begin() + static_cast<std::ptrdiff_t>(i), iterable.end())};
}

} // namespace nextpilot::plotscope::base::Iterable
