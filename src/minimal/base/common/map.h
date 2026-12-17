#pragma once

// 对位 VSCode `src/vs/base/common/map.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`getOrSet`（:8）、`mapToString`（:18）、`setToString`（:27）、`ResourceMapKeyFn`（:36）、
// `ResourceMapEntry`（:40）、`isEntries`（:44）、`ResourceMap`（:48）、`ResourceSet`（:160）、
// `Item`（:221）、`Touch`（:228）、`LinkedMap`（:234）、`Cache`（:637）、`LRUCache`（:688）、
// `MRUCache`（:705）、`CounterSet`（:725）、`BidirectionalMap`（:761）、`SetMap`（:821）、
// `mapsStrictEqualIgnoreOrder`（:869）、`NKeyMap`（:899）。
//
// 承载差异（如实标注）：
//   - `Map`/`Set` 落 `std::map` / `std::set`（有序容器，键为 `std::map` 的比较序）。
//   - 基准 `delete(...)` 是 C++ 关键字，统一落 `remove(...)`（同 `SetWithKey.delete` → `remove`
//     的关键字承载）；`LinkedMap` 已自带 `remove`（语义与 `delete` 一致），故两者合并为一个
//     `remove`，不再另立名字。
//   - 基准 `[Symbol.toStringTag]` 是运行时标签，不承载（C++ 无此机制）。
//   - 基准 `get size()` / `get first()` / `get last()` / `get limit()` 等属性访问器落同名方法
//     `size()` / `first()` / `last()` / `limit()`；同名 setter 落参数重载
//     （`limit()` / `limit(int)`、`ratio()` / `ratio(double)`），不新增 set 前缀名。
//   - 基准 `keys()/values()/entries()` 与 `[Symbol.iterator]()` 返回带 `Symbol.dispose` 的
//     `MapIterator`，且迭代期改表会抛 `LinkedMap got modified during iteration.`；C++ 无生成器，
//     落同名方法返回 `std::vector`，`forEach` 仍保留 `_state` 守卫与同一条错误消息。
//     迭代器契约（可中途改表、`dispose`）不承载。
//   - `LinkedMap` 的 `Item` 链按裸指针承载，链上节点的析构由 `~LinkedMap` 负责（基准靠 GC），
//     故 `clear()` 与析构都显式释放。
//   - `NKeyMap` 基准用嵌套 `Map` 避免合成 key 的开销；C++ 落
//     `std::map<std::vector<std::variant<QString, bool, double>>, TValue>`（键向量），
//     `set/get/delete/deleteAll/getAll/values/clear/toString` 语义一致，
//     但不承担「避免合成 key」的性能特征。
//   - `isEntries` 的类型判定（`Array.isArray`）在 C++ 由重载区分，不另设函数。

#include "base/common/uri.h"

#include <QString>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// map.ts:8 `export function getOrSet<K, V>(map: Map<K, V>, key: K, value: V): V`
template <typename K, typename V> V getOrSet(std::map<K, V> &map, const K &key, const V &value)
{
    auto it = map.find(key);
    if (it == map.end())
    {
        it = map.insert({key, value}).first;
    }
    return it->second;
}

// 基准模板里 `${key}` / `${value}` 走 JS 的隐式字符串化；C++ 需要显式转换，统一收敛到
// `mapEntryToText` 这一组重载（QString / 数值 / 带 `toString()` 的类型）。
inline QString mapEntryToText(const QString &value) { return value; }
inline QString mapEntryToText(const char *value) { return QString::fromUtf8(value); }
inline QString mapEntryToText(int value) { return QString::number(value); }
inline QString mapEntryToText(unsigned int value) { return QString::number(value); }
inline QString mapEntryToText(long long value) { return QString::number(value); }
inline QString mapEntryToText(unsigned long long value) { return QString::number(value); }
inline QString mapEntryToText(double value) { return QString::number(value); }
inline QString mapEntryToText(bool value) { return value ? QStringLiteral("true") : QStringLiteral("false"); }
inline QString mapEntryToText(const foundation::URI &value) { return value.toString(); }
template <typename T> inline QString mapEntryToText(const T &value) { return value.toString(); }

// map.ts:18 `export function mapToString<K, V>(map: Map<K, V>): string`
template <typename K, typename V> QString mapToString(const std::map<K, V> &map)
{
    QStringList entries;
    for (const auto &entry : map)
    {
        entries.push_back(mapEntryToText(entry.first) + QStringLiteral(" => ") + mapEntryToText(entry.second));
    }
    return QStringLiteral("Map(%1) {%2}").arg(map.size()).arg(entries.join(QStringLiteral(", ")));
}

// map.ts:27 `export function setToString<K>(set: Set<K>): string`
template <typename K> QString setToString(const std::set<K> &set)
{
    QStringList entries;
    for (const K &value : set)
    {
        entries.push_back(mapEntryToText(value));
    }
    return QStringLiteral("Set(%1) {%2}").arg(set.size()).arg(entries.join(QStringLiteral(", ")));
}

// map.ts:36 `interface ResourceMapKeyFn`
using ResourceMapKeyFn = std::function<QString(const foundation::URI &)>;

// map.ts:40 `class ResourceMapEntry<T>`
template <typename T> struct ResourceMapEntry
{
    foundation::URI uri;
    T value;
};

// map.ts:48 `export class ResourceMap<T> implements Map<URI, T>`
template <typename T> class ResourceMap
{
public:
    // map.ts:50 `private static readonly defaultToKey`
    static QString defaultToKey(const foundation::URI &resource) { return resource.toString(); }

    // map.ts:61 `constructor(toKey?: ResourceMapKeyFn)`
    explicit ResourceMap(const ResourceMapKeyFn &toKey = nullptr)
        : _toKey(toKey ? toKey : static_cast<ResourceMapKeyFn>(&ResourceMap::defaultToKey))
    {
    }

    // map.ts:68 `constructor(other?: ResourceMap<T>, toKey?: ResourceMapKeyFn)`
    ResourceMap(const ResourceMap<T> &other, const ResourceMapKeyFn &toKey) : _toKey(toKey ? toKey : other._toKey)
    {
        if (!toKey) // 基准 `this.toKey === arg.toKey` → 直接复制内部表
        {
            _map = other._map;
        }
        else
        {
            for (const auto &entry : other._map)
            {
                set(entry.second.uri, entry.second.value);
            }
        }
    }

    ResourceMap(const ResourceMap<T> &other) = default;

    // map.ts:75 `constructor(entries?: readonly (readonly [URI, T])[], toKey?: ResourceMapKeyFn)`
    explicit ResourceMap(const std::vector<std::pair<foundation::URI, T>> &entries,
                         const ResourceMapKeyFn &toKey = nullptr)
        : _toKey(toKey ? toKey : static_cast<ResourceMapKeyFn>(&ResourceMap::defaultToKey))
    {
        for (const auto &entry : entries)
        {
            set(entry.first, entry.second);
        }
    }

    ResourceMap &set(const foundation::URI &resource, const T &value)
    {
        _map[_toKey(resource)] = ResourceMapEntry<T>{resource, value};
        return *this;
    }

    std::optional<T> get(const foundation::URI &resource) const
    {
        const auto it = _map.find(_toKey(resource));
        if (it == _map.end())
        {
            return std::nullopt;
        }
        return it->second.value;
    }

    bool has(const foundation::URI &resource) const { return _map.find(_toKey(resource)) != _map.end(); }

    int size() const { return static_cast<int>(_map.size()); }

    void clear() { _map.clear(); }

    bool remove(const foundation::URI &resource) { return _map.erase(_toKey(resource)) > 0; }

    void forEach(const std::function<void(const T &, const foundation::URI &, ResourceMap<T> &)> &clb)
    {
        for (auto &entry : _map)
        {
            clb(entry.second.value, entry.second.uri, *this);
        }
    }

    std::vector<T> values() const
    {
        std::vector<T> result;
        result.reserve(_map.size());
        for (const auto &entry : _map)
        {
            result.push_back(entry.second.value);
        }
        return result;
    }

    std::vector<foundation::URI> keys() const
    {
        std::vector<foundation::URI> result;
        result.reserve(_map.size());
        for (const auto &entry : _map)
        {
            result.push_back(entry.second.uri);
        }
        return result;
    }

    std::vector<std::pair<foundation::URI, T>> entries() const
    {
        std::vector<std::pair<foundation::URI, T>> result;
        result.reserve(_map.size());
        for (const auto &entry : _map)
        {
            result.emplace_back(entry.second.uri, entry.second.value);
        }
        return result;
    }

private:
    std::map<QString, ResourceMapEntry<T>> _map;
    ResourceMapKeyFn _toKey;
};

// map.ts:160 `export class ResourceSet implements Set<URI>`
class ResourceSet
{
public:
    explicit ResourceSet(const ResourceMapKeyFn &toKey = nullptr) : _map(toKey) {}

    ResourceSet(const std::vector<foundation::URI> &entries, const ResourceMapKeyFn &toKey = nullptr) : _map(toKey)
    {
        for (const foundation::URI &entry : entries)
        {
            add(entry);
        }
    }

    int size() const { return _map.size(); }

    ResourceSet &add(const foundation::URI &value)
    {
        _map.set(value, value);
        return *this;
    }

    void clear() { _map.clear(); }

    bool remove(const foundation::URI &value) { return _map.remove(value); }

    void forEach(const std::function<void(const foundation::URI &, const foundation::URI &, ResourceSet &)> &callbackfn)
    {
        _map.forEach([&callbackfn, this](const foundation::URI &value, const foundation::URI &key,
                                         ResourceMap<foundation::URI> &) { callbackfn(key, key, *this); });
    }

    bool has(const foundation::URI &value) const { return _map.has(value); }

    std::vector<std::pair<foundation::URI, foundation::URI>> entries() const
    {
        std::vector<std::pair<foundation::URI, foundation::URI>> result;
        for (const std::pair<foundation::URI, foundation::URI> &entry : _map.entries())
        {
            result.emplace_back(entry.first, entry.first);
        }
        return result;
    }

    std::vector<foundation::URI> keys() const { return _map.keys(); }

    std::vector<foundation::URI> values() const { return _map.keys(); }

private:
    ResourceMap<foundation::URI> _map;
};

// map.ts:221 `interface Item<K, V>`
template <typename K, typename V> struct Item
{
    Item<K, V> *previous = nullptr;
    Item<K, V> *next = nullptr;
    K key;
    V value;
};

// map.ts:228 `export const enum Touch`
enum class Touch
{
    None = 0,
    AsOld = 1,
    AsNew = 2
};

// map.ts:234 `export class LinkedMap<K, V> implements Map<K, V>`
template <typename K, typename V> class LinkedMap
{
public:
    LinkedMap() = default;

    LinkedMap(const LinkedMap &) = delete;
    LinkedMap &operator=(const LinkedMap &) = delete;

    virtual ~LinkedMap() { releaseItems(); }

    void clear()
    {
        releaseItems();
        _size = 0;
        _state++;
    }

    bool isEmpty() const { return !_head && !_tail; }

    int size() const { return _size; }

    std::optional<V> first() const { return _head ? std::optional<V>(_head->value) : std::nullopt; }

    std::optional<V> last() const { return _tail ? std::optional<V>(_tail->value) : std::nullopt; }

    bool has(const K &key) const { return _map.find(key) != _map.end(); }

    std::optional<V> get(const K &key, Touch touch = Touch::None)
    {
        Item<K, V> *const item = findItem(key);
        if (!item)
        {
            return std::nullopt;
        }
        if (touch != Touch::None)
        {
            this->touch(item, touch);
        }
        return item->value;
    }

    LinkedMap &set(const K &key, const V &value, Touch touch = Touch::None)
    {
        Item<K, V> *item = findItem(key);
        if (item)
        {
            item->value = value;
            if (touch != Touch::None)
            {
                this->touch(item, touch);
            }
        }
        else
        {
            item = new Item<K, V>{nullptr, nullptr, key, value};
            switch (touch)
            {
                case Touch::None: addItemLast(item); break;
                case Touch::AsOld: addItemFirst(item); break;
                case Touch::AsNew: addItemLast(item); break;
                default: addItemLast(item); break;
            }
            _map[key] = item;
            _size++;
        }
        return *this;
    }

    // 基准 `delete(key)` 与 `remove(key)`：合并为 `remove`（见文件头）
    std::optional<V> remove(const K &key)
    {
        Item<K, V> *const item = findItem(key);
        if (!item)
        {
            return std::nullopt;
        }
        _map.erase(key);
        const std::optional<V> value = item->value;
        removeItem(item);
        _size--;
        return value;
    }

    std::optional<V> shift()
    {
        if (!_head && !_tail)
        {
            return std::nullopt;
        }
        if (!_head || !_tail)
        {
            throw std::runtime_error("Invalid list");
        }
        Item<K, V> *const item = _head;
        _map.erase(item->key);
        const std::optional<V> value = item->value;
        removeItem(item);
        _size--;
        return value;
    }

    void forEach(const std::function<void(const V &, const K &, LinkedMap<K, V> &)> &callbackfn)
    {
        const int state = _state;
        Item<K, V> *current = _head;
        while (current)
        {
            callbackfn(current->value, current->key, *this);
            if (_state != state)
            {
                throw std::runtime_error("LinkedMap got modified during iteration.");
            }
            current = current->next;
        }
    }

    std::vector<K> keys() const
    {
        std::vector<K> result;
        for (const Item<K, V> *current = _head; current; current = current->next)
        {
            result.push_back(current->key);
        }
        return result;
    }

    std::vector<V> values() const
    {
        std::vector<V> result;
        for (const Item<K, V> *current = _head; current; current = current->next)
        {
            result.push_back(current->value);
        }
        return result;
    }

    std::vector<std::pair<K, V>> entries() const
    {
        std::vector<std::pair<K, V>> result;
        for (const Item<K, V> *current = _head; current; current = current->next)
        {
            result.emplace_back(current->key, current->value);
        }
        return result;
    }

    std::vector<std::pair<K, V>> toJSON() const { return entries(); }

    void fromJSON(const std::vector<std::pair<K, V>> &data)
    {
        clear();
        for (const std::pair<K, V> &entry : data)
        {
            set(entry.first, entry.second);
        }
    }

protected:
    void trimOld(int newSize)
    {
        if (newSize >= size())
        {
            return;
        }
        if (newSize == 0)
        {
            clear();
            return;
        }
        Item<K, V> *current = _head;
        int currentSize = size();
        while (current && currentSize > newSize)
        {
            Item<K, V> *const next = current->next;
            _map.erase(current->key);
            delete current;
            current = next;
            currentSize--;
        }
        _head = current;
        _size = currentSize;
        if (current)
        {
            current->previous = nullptr;
        }
        _state++;
    }

    void trimNew(int newSize)
    {
        if (newSize >= size())
        {
            return;
        }
        if (newSize == 0)
        {
            clear();
            return;
        }
        Item<K, V> *current = _tail;
        int currentSize = size();
        while (current && currentSize > newSize)
        {
            Item<K, V> *const previous = current->previous;
            _map.erase(current->key);
            delete current;
            current = previous;
            currentSize--;
        }
        _tail = current;
        _size = currentSize;
        if (current)
        {
            current->next = nullptr;
        }
        _state++;
    }

private:
    Item<K, V> *findItem(const K &key) const
    {
        const auto it = _map.find(key);
        return it == _map.end() ? nullptr : it->second;
    }

    void releaseItems()
    {
        Item<K, V> *current = _head;
        while (current)
        {
            Item<K, V> *const next = current->next;
            delete current;
            current = next;
        }
        _head = nullptr;
        _tail = nullptr;
        _map.clear();
    }

    void addItemFirst(Item<K, V> *item)
    {
        // First time Insert
        if (!_head && !_tail)
        {
            _tail = item;
        }
        else if (!_head)
        {
            throw std::runtime_error("Invalid list");
        }
        else
        {
            item->next = _head;
            _head->previous = item;
        }
        _head = item;
        _state++;
    }

    void addItemLast(Item<K, V> *item)
    {
        // First time Insert
        if (!_head && !_tail)
        {
            _head = item;
        }
        else if (!_tail)
        {
            throw std::runtime_error("Invalid list");
        }
        else
        {
            item->previous = _tail;
            _tail->next = item;
        }
        _tail = item;
        _state++;
    }

    void removeItem(Item<K, V> *item)
    {
        if (item == _head && item == _tail)
        {
            _head = nullptr;
            _tail = nullptr;
        }
        else if (item == _head)
        {
            // This can only happen if size === 1 which is handled
            // by the case above.
            if (!item->next)
            {
                throw std::runtime_error("Invalid list");
            }
            item->next->previous = nullptr;
            _head = item->next;
        }
        else if (item == _tail)
        {
            // This can only happen if size === 1 which is handled
            // by the case above.
            if (!item->previous)
            {
                throw std::runtime_error("Invalid list");
            }
            item->previous->next = nullptr;
            _tail = item->previous;
        }
        else
        {
            Item<K, V> *const next = item->next;
            Item<K, V> *const previous = item->previous;
            if (!next || !previous)
            {
                throw std::runtime_error("Invalid list");
            }
            next->previous = previous;
            previous->next = next;
        }
        item->next = nullptr;
        item->previous = nullptr;
        delete item;
        _state++;
    }

    void touch(Item<K, V> *item, Touch touch)
    {
        if (!_head || !_tail)
        {
            throw std::runtime_error("Invalid list");
        }
        if (touch != Touch::AsOld && touch != Touch::AsNew)
        {
            return;
        }

        if (touch == Touch::AsOld)
        {
            if (item == _head)
            {
                return;
            }

            Item<K, V> *const next = item->next;
            Item<K, V> *const previous = item->previous;

            // Unlink the item
            if (item == _tail)
            {
                // previous must be defined since item was not head but is tail
                // So there are more than on item in the map
                previous->next = nullptr;
                _tail = previous;
            }
            else
            {
                // Both next and previous are not undefined since item was neither head nor tail.
                next->previous = previous;
                previous->next = next;
            }

            // Insert the node at head
            item->previous = nullptr;
            item->next = _head;
            _head->previous = item;
            _head = item;
            _state++;
        }
        else if (touch == Touch::AsNew)
        {
            if (item == _tail)
            {
                return;
            }

            Item<K, V> *const next = item->next;
            Item<K, V> *const previous = item->previous;

            // Unlink the item.
            if (item == _head)
            {
                // next must be defined since item was not tail but is head
                // So there are more than on item in the map
                next->previous = nullptr;
                _head = next;
            }
            else
            {
                // Both next and previous are not undefined since item was neither head nor tail.
                next->previous = previous;
                previous->next = next;
            }
            item->next = nullptr;
            item->previous = _tail;
            _tail->next = item;
            _tail = item;
            _state++;
        }
    }

    std::map<K, Item<K, V> *> _map;
    Item<K, V> *_head = nullptr;
    Item<K, V> *_tail = nullptr;
    int _size = 0;
    int _state = 0;
};

// map.ts:637 `abstract class Cache<K, V> extends LinkedMap<K, V>`
template <typename K, typename V> class Cache : public LinkedMap<K, V>
{
public:
    Cache(int limit, double ratio = 1) : _limit(limit), _ratio(std::min(std::max(0.0, ratio), 1.0)) {}

    int limit() const { return _limit; }

    void limit(int value)
    {
        _limit = value;
        checkTrim();
    }

    double ratio() const { return _ratio; }

    void ratio(double value)
    {
        _ratio = std::min(std::max(0.0, value), 1.0);
        checkTrim();
    }

    std::optional<V> get(const K &key, Touch touch = Touch::AsNew) { return LinkedMap<K, V>::get(key, touch); }

    std::optional<V> peek(const K &key) { return LinkedMap<K, V>::get(key, Touch::None); }

    Cache &set(const K &key, const V &value)
    {
        LinkedMap<K, V>::set(key, value, Touch::AsNew);
        return *this;
    }

protected:
    void checkTrim()
    {
        if (this->size() > _limit)
        {
            trim(static_cast<int>(std::lround(_limit * _ratio)));
        }
    }

    virtual void trim(int newSize) = 0;

    int _limit;
    double _ratio;
};

// map.ts:688 `export class LRUCache<K, V> extends Cache<K, V>`
template <typename K, typename V> class LRUCache : public Cache<K, V>
{
public:
    explicit LRUCache(int limit, double ratio = 1) : Cache<K, V>(limit, ratio) {}

    LRUCache &set(const K &key, const V &value)
    {
        Cache<K, V>::set(key, value);
        this->checkTrim();
        return *this;
    }

protected:
    void trim(int newSize) override { this->trimOld(newSize); }
};

// map.ts:705 `export class MRUCache<K, V> extends Cache<K, V>`
template <typename K, typename V> class MRUCache : public Cache<K, V>
{
public:
    explicit MRUCache(int limit, double ratio = 1) : Cache<K, V>(limit, ratio) {}

    MRUCache &set(const K &key, const V &value)
    {
        if (this->_limit <= this->size() && !this->has(key))
        {
            this->trim(static_cast<int>(std::lround(this->_limit * this->_ratio)) - 1);
        }

        Cache<K, V>::set(key, value);
        return *this;
    }

protected:
    void trim(int newSize) override { this->trimNew(newSize); }
};

// map.ts:725 `export class CounterSet<T>`
template <typename T> class CounterSet
{
public:
    CounterSet &add(const T &value)
    {
        _map[value] = (_map.count(value) ? _map[value] : 0) + 1;
        return *this;
    }

    bool remove(const T &value)
    {
        int counter = _map.count(value) ? _map[value] : 0;

        if (counter == 0)
        {
            return false;
        }

        counter--;

        if (counter == 0)
        {
            _map.erase(value);
        }
        else
        {
            _map[value] = counter;
        }

        return true;
    }

    bool has(const T &value) const { return _map.find(value) != _map.end(); }

private:
    std::map<T, int> _map;
};

// map.ts:761 `export class BidirectionalMap<K, V>`
template <typename K, typename V> class BidirectionalMap
{
public:
    explicit BidirectionalMap(const std::vector<std::pair<K, V>> &entries = {})
    {
        for (const std::pair<K, V> &entry : entries)
        {
            set(entry.first, entry.second);
        }
    }

    void clear()
    {
        _m1.clear();
        _m2.clear();
    }

    void set(const K &key, const V &value)
    {
        const auto previousValue = _m1.find(key);
        if (previousValue != _m1.end())
        {
            _m2.erase(previousValue->second);
        }
        _m1[key] = value;
        _m2[value] = key;
    }

    std::optional<V> get(const K &key) const
    {
        const auto it = _m1.find(key);
        return it == _m1.end() ? std::nullopt : std::optional<V>(it->second);
    }

    std::optional<K> getKey(const V &value) const
    {
        const auto it = _m2.find(value);
        return it == _m2.end() ? std::nullopt : std::optional<K>(it->second);
    }

    bool remove(const K &key)
    {
        const auto value = _m1.find(key);
        if (value == _m1.end())
        {
            return false;
        }
        _m1.erase(key);
        _m2.erase(value->second);
        return true;
    }

    void forEach(const std::function<void(const V &, const K &, BidirectionalMap<K, V> &)> &callbackfn)
    {
        for (auto &entry : _m1)
        {
            callbackfn(entry.second, entry.first, *this);
        }
    }

    std::vector<K> keys() const
    {
        std::vector<K> result;
        for (const auto &entry : _m1)
        {
            result.push_back(entry.first);
        }
        return result;
    }

    std::vector<V> values() const
    {
        std::vector<V> result;
        for (const auto &entry : _m1)
        {
            result.push_back(entry.second);
        }
        return result;
    }

private:
    std::map<K, V> _m1;
    std::map<V, K> _m2;
};

// map.ts:821 `export class SetMap<K, V>`
template <typename K, typename V> class SetMap
{
public:
    void add(const K &key, const V &value) { _map[key].insert(value); }

    void remove(const K &key, const V &value)
    {
        const auto it = _map.find(key);

        if (it == _map.end())
        {
            return;
        }

        it->second.erase(value);

        if (it->second.empty())
        {
            _map.erase(key);
        }
    }

    void forEach(const K &key, const std::function<void(const V &)> &fn) const
    {
        const auto it = _map.find(key);

        if (it == _map.end())
        {
            return;
        }

        for (const V &value : it->second)
        {
            fn(value);
        }
    }

    std::set<V> get(const K &key) const
    {
        const auto it = _map.find(key);
        if (it == _map.end())
        {
            return std::set<V>();
        }
        return it->second;
    }

private:
    std::map<K, std::set<V>> _map;
};

// map.ts:869 `export function mapsStrictEqualIgnoreOrder(a, b)`
template <typename K, typename V> bool mapsStrictEqualIgnoreOrder(const std::map<K, V> &a, const std::map<K, V> &b)
{
    if (&a == &b)
    {
        return true;
    }

    if (a.size() != b.size())
    {
        return false;
    }

    for (const auto &entry : a)
    {
        const auto other = b.find(entry.first);
        if (other == b.end() || !(other->second == entry.second))
        {
            return false;
        }
    }

    for (const auto &entry : b)
    {
        if (a.find(entry.first) == a.end())
        {
            return false;
        }
    }

    return true;
}

// map.ts:899 `export class NKeyMap<TValue, TKeys extends (string | boolean | number)[]>`
// 键域落 `std::variant<QString, bool, double>`（见文件头）。
template <typename TValue> class NKeyMap
{
public:
    void set(const TValue &value, const std::vector<std::variant<QString, bool, double>> &keys) { _data[keys] = value; }

    std::optional<TValue> get(const std::vector<std::variant<QString, bool, double>> &keys) const
    {
        const auto it = _data.find(keys);
        return it == _data.end() ? std::nullopt : std::optional<TValue>(it->second);
    }

    bool remove(const std::vector<std::variant<QString, bool, double>> &keys) { return _data.erase(keys) > 0; }

    bool deleteAll(const std::vector<std::variant<QString, bool, double>> &keys)
    {
        if (keys.empty())
        {
            const bool hadData = !_data.empty();
            _data.clear();
            return hadData;
        }
        return remove(keys);
    }

    void clear() { _data.clear(); }

    std::vector<TValue> getAll(const std::vector<std::variant<QString, bool, double>> &keys) const
    {
        std::vector<TValue> result;
        if (keys.empty())
        {
            for (const auto &entry : _data)
            {
                result.push_back(entry.second);
            }
            return result;
        }
        for (const auto &entry : _data)
        {
            if (entry.first.size() >= keys.size() && std::equal(keys.begin(), keys.end(), entry.first.begin()))
            {
                result.push_back(entry.second);
            }
        }
        return result;
    }

    std::vector<TValue> values() const
    {
        std::vector<TValue> result;
        result.reserve(_data.size());
        for (const auto &entry : _data)
        {
            result.push_back(entry.second);
        }
        return result;
    }

    // Get a textual representation of the map for debugging purposes.
    QString toString() const
    {
        QString result;
        for (const auto &entry : _data)
        {
            QStringList keyParts;
            for (const std::variant<QString, bool, double> &key : entry.first)
            {
                if (std::holds_alternative<QString>(key))
                {
                    keyParts.push_back(std::get<QString>(key));
                }
                else if (std::holds_alternative<bool>(key))
                {
                    keyParts.push_back(std::get<bool>(key) ? QStringLiteral("true") : QStringLiteral("false"));
                }
                else
                {
                    keyParts.push_back(QString::number(std::get<double>(key)));
                }
            }
            result += QStringLiteral("%1: %2\n").arg(keyParts.join(QStringLiteral("/")), mapEntryToText(entry.second));
        }
        return result;
    }

private:
    std::map<std::vector<std::variant<QString, bool, double>>, TValue> _data;
};

} // namespace nextpilot::plotscope::base
