#pragma once

// 对位 VSCode `src/vs/base/common/collections.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件已搬：
//   - `IStringDictionary`（collections.ts:11）、`INumberDictionary`（:17）——基准是
//     `Record<string, V>` / `Record<number, V>` 的类型别名，C++ 用 `std::map` 别名承载。
//   - `groupBy`（:23）、`groupByMap`（:36）、`diffSets`（:47）、`equalSets`（:63）、
//     `diffMaps`（:76）、`intersection`（:91）
//   - `SetWithKey`（:103-175）
//
// 语言承载差异（如实标注）：
//   - 基准返回匿名对象 `{ removed, added }`（diffSets / diffMaps）→ `std::pair`
//     （`first` = removed、`second` = added），字段次序与基准同序。
//   - `SetWithKey.delete`（collections.ts:122）在 C++ 是保留关键字，改名为 `remove`
//     （唯一允许的改名：语言关键字冲突），行为与基准 `delete` 一致。
//   - `SetWithKey` 的 `_map` 在基准是 `Map`（迭代序 = 插入序）；C++ 用
//     `std::vector<std::pair<QString, T>>` 保插入序，代价是查找为线性扫描，已在实现处注明。
//   - `SetWithKey` 的 `toKey` 返回 `unknown`（可作 Map 键），C++ 收窄为 `QString`（需要可比较键）。
//   - 基准 `entries()` / `values()` / `keys()` 是 generator，C++ 返回 `std::vector` 立即求值；
//     `[Symbol.iterator]` 与 `forEach(thisArg)` 分别是 `values()` 与 `forEach(callbackfn)`，
//     `[Symbol.toStringTag]` 无运行期对位，未承载。
//   - `groupBy` 的键域基准是 `string | number | symbol`，C++ 保持模板参数 `K`
//     （调用点传入 `QString` 或整数类型），不去猜具体键类型。

#include <QString>

#include <functional>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

/**
 * An interface for a JavaScript object that acts a dictionary. The keys are strings.
 */
// collections.ts:11 `export type IStringDictionary<V> = Record<string, V>`
template <typename V> using IStringDictionary = std::map<QString, V>;

/**
 * An interface for a JavaScript object that acts a dictionary. The keys are numbers.
 */
// collections.ts:17 `export type INumberDictionary<V> = Record<number, V>`
template <typename V> using INumberDictionary = std::map<int, V>;

/**
 * Groups the collection into a dictionary based on the provided group function.
 */
// collections.ts:23 `export function groupBy<K, V>(data, groupFn): Partial<Record<K, V[]>>`
template <typename K, typename V, typename F>
inline std::map<K, std::vector<V>> groupBy(const std::vector<V> &data, F groupFn)
{
    std::map<K, std::vector<V>> result;
    for (const V &element : data)
    {
        result[groupFn(element)].push_back(element);
    }
    return result;
}

// collections.ts:36 `export function groupByMap<K, V>(data, groupFn): Map<K, V[]>`
template <typename K, typename V, typename F>
inline std::map<K, std::vector<V>> groupByMap(const std::vector<V> &data, F groupFn)
{
    std::map<K, std::vector<V>> result;
    for (const V &element : data)
    {
        result[groupFn(element)].push_back(element);
    }
    return result;
}

// collections.ts:47 `export function diffSets<T>(before, after): { removed: T[]; added: T[] }`
template <typename T>
inline std::pair<std::vector<T>, std::vector<T>> diffSets(const std::set<T> &before, const std::set<T> &after)
{
    std::vector<T> removed;
    std::vector<T> added;
    for (const T &element : before)
    {
        if (after.find(element) == after.end())
        {
            removed.push_back(element);
        }
    }
    for (const T &element : after)
    {
        if (before.find(element) == before.end())
        {
            added.push_back(element);
        }
    }
    return {removed, added};
}

/**
 * Checks whether two sets contain exactly the same elements.
 */
// collections.ts:63 `export function equalSets<T>(a, b): boolean`
template <typename T> inline bool equalSets(const std::set<T> &a, const std::set<T> &b)
{
    if (a.size() != b.size())
    {
        return false;
    }
    for (const T &element : a)
    {
        if (b.find(element) == b.end())
        {
            return false;
        }
    }
    return true;
}

// collections.ts:76 `export function diffMaps<K, V>(before, after): { removed: V[]; added: V[] }`
template <typename K, typename V>
inline std::pair<std::vector<V>, std::vector<V>> diffMaps(const std::map<K, V> &before, const std::map<K, V> &after)
{
    std::vector<V> removed;
    std::vector<V> added;
    for (const auto &entry : before)
    {
        if (after.find(entry.first) == after.end())
        {
            removed.push_back(entry.second);
        }
    }
    for (const auto &entry : after)
    {
        if (before.find(entry.first) == before.end())
        {
            added.push_back(entry.second);
        }
    }
    return {removed, added};
}

/**
 * Computes the intersection of two sets.
 */
// collections.ts:91 `export function intersection<T>(setA: Set<T>, setB: Iterable<T>): Set<T>`
template <typename T, typename Container>
inline std::set<T> intersection(const std::set<T> &setA, const Container &setB)
{
    std::set<T> result;
    for (const T &element : setB)
    {
        if (setA.find(element) != setA.end())
        {
            result.insert(element);
        }
    }
    return result;
}

// collections.ts:103 `export class SetWithKey<T> implements Set<T>`
template <typename T> class SetWithKey
{
public:
    SetWithKey(const std::vector<T> &values, const std::function<QString(const T &)> &toKey) : _toKey(toKey)
    {
        for (const T &value : values)
        {
            add(value);
        }
    }

    size_t size() const { return _map.size(); }

    SetWithKey &add(const T &value)
    {
        const QString key = _toKey(value);
        for (auto &entry : _map)
        {
            if (entry.first == key)
            {
                entry.second = value;
                return *this;
            }
        }
        _map.emplace_back(key, value);
        return *this;
    }

    // 基准名为 `delete`（C++ 保留关键字，改名 remove），语义一致：按 toKey 删除。
    bool remove(const T &value)
    {
        const QString key = _toKey(value);
        for (auto it = _map.begin(); it != _map.end(); ++it)
        {
            if (it->first == key)
            {
                _map.erase(it);
                return true;
            }
        }
        return false;
    }

    bool has(const T &value) const
    {
        const QString key = _toKey(value);
        for (const auto &entry : _map)
        {
            if (entry.first == key)
            {
                return true;
            }
        }
        return false;
    }

    std::vector<std::pair<T, T>> entries() const
    {
        std::vector<std::pair<T, T>> result;
        for (const auto &entry : _map)
        {
            result.emplace_back(entry.second, entry.second);
        }
        return result;
    }

    std::vector<T> keys() const { return values(); }

    std::vector<T> values() const
    {
        std::vector<T> result;
        result.reserve(_map.size());
        for (const auto &entry : _map)
        {
            result.push_back(entry.second);
        }
        return result;
    }

    void clear() { _map.clear(); }

    void forEach(const std::function<void(const T &, const T &)> &callbackfn) const
    {
        for (const auto &entry : _map)
        {
            callbackfn(entry.second, entry.second);
        }
    }

private:
    // 基准 `_map: Map<unknown, T>`；此处按插入序保存（JS Map 的迭代序），查找为线性。
    std::vector<std::pair<QString, T>> _map;
    std::function<QString(const T &)> _toKey;
};

} // namespace nextpilot::plotscope::base
