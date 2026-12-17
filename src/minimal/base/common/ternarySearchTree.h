#pragma once

// 对位 VSCode `src/vs/base/common/ternarySearchTree.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`IKeyIterator`（:12）、`StringIterator`（:21）、`ConfigKeysIterator`（:52）、
// `PathIterator`（:103）、`UriIteratorState`（:164）、`UriIterator`（:168）、`Undef`（:252）、
// `TernarySearchTreeNode`（:265）、`Dir`（:313）、`TernarySearchTree`（:319）。
//
// 承载差异（如实标注）：
//   - 基准 `reset/next` 返回 `this`（链式）→ C++ 返回 `IKeyIterator<K>&`。
//   - 基准 `Undef.Val: unique symbol` 用来把「存了 undefined」与「没存值」区分开；C++ 值域用
//     `std::optional<V>` 表示「没存值」，故 `Val` 符号不承载，`wrap/unwrap` 退化为对 optional 的
//     恒等封装（V 自身是可选类型时可再嵌套一层 optional 表达「存了 undefined」）。
//   - 基准 `node.left/mid/right: Node | undefined` 落裸指针（`nullptr` = undefined），逆序析构由
//     `~TernarySearchTreeNode` 删除三支；旋转按基准原文改指针指向，所有权随之转移，无额外簿记。
//   - 基准 `get heightLeft()/heightRight` 落同名方法 `heightLeft()/heightRight()`
//     （C++ 属性访问靠 `()`，与 `updateHeight()` 的调用点同步改）。
//   - 基准 `TernarySearchTree.delete` 的 `delete` 是 C++ 关键字，改名 `remove`
//     （同 `SetWithKey.delete` → `remove` 的关键字承载）；`deleteSuperstr` 同改 `removeSuperstr`。
//   - 基准 `*[Symbol.iterator]()` 是生成器，C++ 无对应语法，落同名语义的 `entries()`
//      返回 `std::vector<std::pair<K, V>>`（`_entries` 本就是先收集后迭代，语义一致）。
//   - 基准 `_findSuperstrOrElement` 的两个重载（`allowValue: true` 返回 `V`，`false` 返回迭代器）
//     只靠字面量参数值区分返回类型，C++ 落单函数返回
//     `std::optional<std::variant<V, std::vector<std::pair<K, V>>>>`。
//   - 基准 `findSubstr` 里 `Undef.unwrap(node.value) || candidate` 用的是 JS 真值判断（V 为
//     `0`/`''`/`false` 时会继续沿用 candidate）；C++ 无法对任意 V 求真值，承载为「有值即取」，
//     这是本文件唯一一处语义收窄，调用方不得依赖 V 的假值语义。
//   - `shuffle`（arrays.ts:516）→ `foundation::shuffle`；`assert`（assert.ts）→
//     `foundation::assert`；`CharCode` → `foundation::CharCode`；`compare*` →
//     `foundation::strings::compare*`。

#include "base/common/arrays.h"
#include "base/common/assert.h"
#include "base/common/charCode.h"
#include "base/common/strings.h"
#include "base/common/uri.h"

#include <QString>

#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// ternarySearchTree.ts:12 `export interface IKeyIterator<K>`
template <typename K> class IKeyIterator
{
public:
    virtual ~IKeyIterator() = default;

    virtual IKeyIterator<K> &reset(const K &key) = 0;
    virtual IKeyIterator<K> &next() = 0;

    virtual bool hasNext() const = 0;
    virtual int cmp(const QString &a) const = 0;
    virtual QString value() const = 0;
};

// ternarySearchTree.ts:21 `export class StringIterator implements IKeyIterator<string>`
class StringIterator final : public IKeyIterator<QString>
{
public:
    StringIterator &reset(const QString &key) override
    {
        _value = key;
        _pos = 0;
        return *this;
    }

    StringIterator &next() override
    {
        _pos += 1;
        return *this;
    }

    bool hasNext() const override { return _pos < _value.length() - 1; }

    int cmp(const QString &a) const override
    {
        const int aCode = static_cast<int>(a.at(0).unicode());
        const int thisCode = static_cast<int>(_value.at(_pos).unicode());
        return aCode - thisCode;
    }

    QString value() const override { return QString(_value.at(_pos)); }

private:
    QString _value;
    int _pos = 0;
};

// ternarySearchTree.ts:52 `export class ConfigKeysIterator implements IKeyIterator<string>`
class ConfigKeysIterator final : public IKeyIterator<QString>
{
public:
    explicit ConfigKeysIterator(bool caseSensitive = true) : _caseSensitive(caseSensitive) {}

    ConfigKeysIterator &reset(const QString &key) override
    {
        _value = key;
        _from = 0;
        _to = 0;
        return next();
    }

    bool hasNext() const override { return _to < _value.length(); }

    ConfigKeysIterator &next() override
    {
        // this._data = key.split(/[\\/]/).filter(s => !!s);
        _from = _to;
        bool justSeps = true;
        for (; _to < _value.length(); _to++)
        {
            const unsigned int ch = _value.at(_to).unicode();
            if (ch == static_cast<unsigned int>(foundation::CharCode::Period))
            {
                if (justSeps)
                {
                    _from++;
                }
                else
                {
                    break;
                }
            }
            else
            {
                justSeps = false;
            }
        }
        return *this;
    }

    int cmp(const QString &a) const override
    {
        return _caseSensitive ? foundation::strings::compareSubstring(a, _value, 0, a.length(), _from, _to)
                              : foundation::strings::compareSubstringIgnoreCase(a, _value, 0, a.length(), _from, _to);
    }

    QString value() const override { return _value.mid(_from, _to - _from); }

private:
    const bool _caseSensitive;
    QString _value;
    int _from = 0;
    int _to = 0;
};

// ternarySearchTree.ts:103 `export class PathIterator implements IKeyIterator<string>`
class PathIterator final : public IKeyIterator<QString>
{
public:
    explicit PathIterator(bool splitOnBackslash = true, bool caseSensitive = true)
        : _splitOnBackslash(splitOnBackslash), _caseSensitive(caseSensitive)
    {
    }

    PathIterator &reset(const QString &key) override
    {
        _from = 0;
        _to = 0;
        _value = key;
        _valueLen = key.length();
        for (int pos = key.length() - 1; pos >= 0; pos--, _valueLen--)
        {
            const unsigned int ch = _value.at(pos).unicode();
            if (!(ch == static_cast<unsigned int>(foundation::CharCode::Slash) ||
                  (_splitOnBackslash && ch == static_cast<unsigned int>(foundation::CharCode::Backslash))))
            {
                break;
            }
        }

        return next();
    }

    bool hasNext() const override { return _to < _valueLen; }

    PathIterator &next() override
    {
        // this._data = key.split(/[\\/]/).filter(s => !!s);
        _from = _to;
        bool justSeps = true;
        for (; _to < _valueLen; _to++)
        {
            const unsigned int ch = _value.at(_to).unicode();
            if (ch == static_cast<unsigned int>(foundation::CharCode::Slash) ||
                (_splitOnBackslash && ch == static_cast<unsigned int>(foundation::CharCode::Backslash)))
            {
                if (justSeps)
                {
                    _from++;
                }
                else
                {
                    break;
                }
            }
            else
            {
                justSeps = false;
            }
        }
        return *this;
    }

    int cmp(const QString &a) const override
    {
        return _caseSensitive ? foundation::strings::compareSubstring(a, _value, 0, a.length(), _from, _to)
                              : foundation::strings::compareSubstringIgnoreCase(a, _value, 0, a.length(), _from, _to);
    }

    QString value() const override { return _value.mid(_from, _to - _from); }

private:
    // 基准 `private readonly` 的构造参数存字段不落 `const`：`UriIterator::reset` 会整体重赋
    // `_pathIterator`，带 const 成员会删除赋值算子（同 color.h / editArcTracker.h 已登记写法）。
    bool _splitOnBackslash;
    bool _caseSensitive;
    QString _value;
    int _valueLen = 0;
    int _from = 0;
    int _to = 0;
};

// ternarySearchTree.ts:164 `const enum UriIteratorState`
enum class UriIteratorState
{
    Scheme = 1,
    Authority = 2,
    Path = 3,
    Query = 4,
    Fragment = 5
};

// ternarySearchTree.ts:168 `export class UriIterator implements IKeyIterator<URI>`
class UriIterator final : public IKeyIterator<foundation::URI>
{
public:
    UriIterator(std::function<bool(const foundation::URI &)> ignorePathCasing,
                std::function<bool(const foundation::URI &)> ignoreQueryAndFragment)
        : _ignorePathCasing(std::move(ignorePathCasing)), _ignoreQueryAndFragment(std::move(ignoreQueryAndFragment))
    {
    }

    UriIterator &reset(const foundation::URI &key) override
    {
        _value = key;
        _states.clear();
        if (!_value.scheme().isEmpty())
        {
            _states.push_back(UriIteratorState::Scheme);
        }
        if (!_value.authority().isEmpty())
        {
            _states.push_back(UriIteratorState::Authority);
        }
        if (!_value.path().isEmpty())
        {
            _pathIterator = PathIterator(false, !_ignorePathCasing(key));
            _pathIterator.reset(key.path());
            if (!_pathIterator.value().isEmpty())
            {
                _states.push_back(UriIteratorState::Path);
            }
        }
        if (!_ignoreQueryAndFragment(key))
        {
            if (!_value.query().isEmpty())
            {
                _states.push_back(UriIteratorState::Query);
            }
            if (!_value.fragment().isEmpty())
            {
                _states.push_back(UriIteratorState::Fragment);
            }
        }
        _stateIdx = 0;
        return *this;
    }

    UriIterator &next() override
    {
        if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Path && _pathIterator.hasNext())
        {
            _pathIterator.next();
        }
        else
        {
            _stateIdx += 1;
        }
        return *this;
    }

    bool hasNext() const override
    {
        return (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Path && _pathIterator.hasNext()) ||
               _stateIdx < static_cast<int>(_states.size()) - 1;
    }

    int cmp(const QString &a) const override
    {
        if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Scheme)
        {
            return foundation::strings::compareIgnoreCase(a, _value.scheme());
        }
        else if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Authority)
        {
            return foundation::strings::compareIgnoreCase(a, _value.authority());
        }
        else if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Path)
        {
            return _pathIterator.cmp(a);
        }
        else if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Query)
        {
            return foundation::strings::compare(a, _value.query());
        }
        else if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Fragment)
        {
            return foundation::strings::compare(a, _value.fragment());
        }
        throw std::logic_error("unreachable");
    }

    QString value() const override
    {
        if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Scheme)
        {
            return _value.scheme();
        }
        else if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Authority)
        {
            return _value.authority();
        }
        else if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Path)
        {
            return _pathIterator.value();
        }
        else if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Query)
        {
            return _value.query();
        }
        else if (_states[static_cast<size_t>(_stateIdx)] == UriIteratorState::Fragment)
        {
            return _value.fragment();
        }
        throw std::logic_error("unreachable");
    }

private:
    const std::function<bool(const foundation::URI &)> _ignorePathCasing;
    const std::function<bool(const foundation::URI &)> _ignoreQueryAndFragment;
    PathIterator _pathIterator;
    foundation::URI _value;
    std::vector<UriIteratorState> _states;
    int _stateIdx = 0;
};

// ternarySearchTree.ts:252 `abstract class Undef`（见文件头：`Val` 符号不承载）
struct Undef
{
    template <typename V> static std::optional<V> wrap(const V &value) { return std::optional<V>(value); }

    template <typename V> static std::optional<V> unwrap(const std::optional<V> &value) { return value; }
};

// ternarySearchTree.ts:265 `class TernarySearchTreeNode<K, V>`
template <typename K, typename V> class TernarySearchTreeNode
{
public:
    ~TernarySearchTreeNode()
    {
        delete left;
        delete mid;
        delete right;
    }

    bool isEmpty() const { return !left && !mid && !right && !value; }

    TernarySearchTreeNode *rotateLeft()
    {
        TernarySearchTreeNode *tmp = right;
        right = tmp->left;
        tmp->left = this;
        updateHeight();
        tmp->updateHeight();
        return tmp;
    }

    TernarySearchTreeNode *rotateRight()
    {
        TernarySearchTreeNode *tmp = left;
        left = tmp->right;
        tmp->right = this;
        updateHeight();
        tmp->updateHeight();
        return tmp;
    }

    void updateHeight() { height = 1 + std::max(heightLeft(), heightRight()); }

    int balanceFactor() const { return heightRight() - heightLeft(); }

    int heightLeft() const { return left ? left->height : 0; }

    int heightRight() const { return right ? right->height : 0; }

    int height = 1;
    QString segment;
    std::optional<V> value;
    std::optional<K> key;
    TernarySearchTreeNode *left = nullptr;
    TernarySearchTreeNode *mid = nullptr;
    TernarySearchTreeNode *right = nullptr;
};

// ternarySearchTree.ts:313 `const enum Dir`
enum class Dir
{
    Left = -1,
    Mid = 0,
    Right = 1
};

// ternarySearchTree.ts:319 `export class TernarySearchTree<K, V>`
template <typename K, typename V> class TernarySearchTree
{
public:
    static TernarySearchTree forUris(std::function<bool(const foundation::URI &)> ignorePathCasing = nullptr,
                                     std::function<bool(const foundation::URI &)> ignoreQueryAndFragment = nullptr)
    {
        if (!ignorePathCasing)
        {
            ignorePathCasing = [](const foundation::URI &) { return false; };
        }
        if (!ignoreQueryAndFragment)
        {
            ignoreQueryAndFragment = [](const foundation::URI &) { return false; };
        }
        return TernarySearchTree(std::make_unique<UriIterator>(ignorePathCasing, ignoreQueryAndFragment));
    }

    static TernarySearchTree forPaths(bool ignorePathCasing = false)
    {
        return TernarySearchTree(std::make_unique<PathIterator>(true, !ignorePathCasing));
    }

    static TernarySearchTree forStrings() { return TernarySearchTree(std::make_unique<StringIterator>()); }

    static TernarySearchTree forConfigKeys() { return TernarySearchTree(std::make_unique<ConfigKeysIterator>()); }

    explicit TernarySearchTree(std::unique_ptr<IKeyIterator<K>> segments) : _iter(std::move(segments)) {}

    TernarySearchTree(const TernarySearchTree &) = delete;
    TernarySearchTree &operator=(const TernarySearchTree &) = delete;
    TernarySearchTree(TernarySearchTree &&other) noexcept : _iter(std::move(other._iter)), _root(other._root)
    {
        other._root = nullptr;
    }
    TernarySearchTree &operator=(TernarySearchTree &&other) noexcept
    {
        if (this != &other)
        {
            std::swap(_iter, other._iter);
            std::swap(_root, other._root);
        }
        return *this;
    }
    ~TernarySearchTree() { delete _root; }

    void clear()
    {
        delete _root;
        _root = nullptr;
    }

    // ternarySearchTree.ts:351 `fill(element: V, keys: readonly K[]): void`
    void fill(const V &element, const std::vector<K> &keys)
    {
        std::vector<K> arr = keys;
        foundation::shuffle(arr);
        for (const K &k : arr)
        {
            set(k, element);
        }
    }

    // ternarySearchTree.ts:355 `fill(values: readonly [K, V][]): void`
    void fill(const std::vector<std::pair<K, V>> &values)
    {
        std::vector<std::pair<K, V>> arr = values;
        foundation::shuffle(arr);
        for (const std::pair<K, V> &entry : arr)
        {
            set(entry.first, entry.second);
        }
    }

    std::optional<V> set(const K &key, const V &element)
    {
        IKeyIterator<K> &iter = _iter->reset(key);
        TernarySearchTreeNode<K, V> *node = nullptr;

        if (!_root)
        {
            _root = new TernarySearchTreeNode<K, V>();
            _root->segment = iter.value();
        }
        std::vector<std::pair<Dir, TernarySearchTreeNode<K, V> *>> stack;

        // find insert_node
        node = _root;
        while (true)
        {
            const int val = iter.cmp(node->segment);
            if (val > 0)
            {
                // left
                if (!node->left)
                {
                    node->left = new TernarySearchTreeNode<K, V>();
                    node->left->segment = iter.value();
                }
                stack.emplace_back(Dir::Left, node);
                node = node->left;
            }
            else if (val < 0)
            {
                // right
                if (!node->right)
                {
                    node->right = new TernarySearchTreeNode<K, V>();
                    node->right->segment = iter.value();
                }
                stack.emplace_back(Dir::Right, node);
                node = node->right;
            }
            else if (iter.hasNext())
            {
                // mid
                iter.next();
                if (!node->mid)
                {
                    node->mid = new TernarySearchTreeNode<K, V>();
                    node->mid->segment = iter.value();
                }
                stack.emplace_back(Dir::Mid, node);
                node = node->mid;
            }
            else
            {
                break;
            }
        }

        // set value
        const std::optional<V> oldElement = Undef::unwrap(node->value);
        node->value = Undef::wrap(element);
        node->key = key;

        // balance
        for (int i = static_cast<int>(stack.size()) - 1; i >= 0; i--)
        {
            TernarySearchTreeNode<K, V> *node = stack[static_cast<size_t>(i)].second;

            node->updateHeight();
            const int bf = node->balanceFactor();

            if (bf < -1 || bf > 1)
            {
                // needs rotate
                const Dir d1 = stack[static_cast<size_t>(i)].first;
                const Dir d2 = stack[static_cast<size_t>(i) + 1].first;

                if (d1 == Dir::Right && d2 == Dir::Right)
                {
                    // right, right -> rotate left
                    stack[static_cast<size_t>(i)].second = node->rotateLeft();
                }
                else if (d1 == Dir::Left && d2 == Dir::Left)
                {
                    // left, left -> rotate right
                    stack[static_cast<size_t>(i)].second = node->rotateRight();
                }
                else if (d1 == Dir::Right && d2 == Dir::Left)
                {
                    // right, left -> double rotate right, left
                    node->right = stack[static_cast<size_t>(i) + 1].second =
                        stack[static_cast<size_t>(i) + 1].second->rotateRight();
                    stack[static_cast<size_t>(i)].second = node->rotateLeft();
                }
                else if (d1 == Dir::Left && d2 == Dir::Right)
                {
                    // left, right -> double rotate left, right
                    node->left = stack[static_cast<size_t>(i) + 1].second =
                        stack[static_cast<size_t>(i) + 1].second->rotateLeft();
                    stack[static_cast<size_t>(i)].second = node->rotateRight();
                }
                else
                {
                    throw std::logic_error("unreachable");
                }

                // patch path to parent
                if (i > 0)
                {
                    switch (stack[static_cast<size_t>(i) - 1].first)
                    {
                        case Dir::Left:
                            stack[static_cast<size_t>(i) - 1].second->left = stack[static_cast<size_t>(i)].second;
                            break;
                        case Dir::Right:
                            stack[static_cast<size_t>(i) - 1].second->right = stack[static_cast<size_t>(i)].second;
                            break;
                        case Dir::Mid:
                            stack[static_cast<size_t>(i) - 1].second->mid = stack[static_cast<size_t>(i)].second;
                            break;
                    }
                }
                else
                {
                    _root = stack[0].second;
                }
            }
        }

        return oldElement;
    }

    std::optional<V> get(const K &key) const
    {
        TernarySearchTreeNode<K, V> *const node = _getNode(key);
        return node ? Undef::unwrap(node->value) : std::nullopt;
    }

    bool has(const K &key) const
    {
        TernarySearchTreeNode<K, V> *const node = _getNode(key);
        if (!node)
        {
            return false;
        }
        return !(!node->value && !node->mid);
    }

    // 基准 `delete(key: K)`：`delete` 是 C++ 关键字，见文件头
    void remove(const K &key) { return _delete(key, false); }

    // 基准 `deleteSuperstr(key: K)`
    void removeSuperstr(const K &key) { return _delete(key, true); }

    std::optional<V> findSubstr(const K &key) const
    {
        IKeyIterator<K> &iter = _iter->reset(key);
        TernarySearchTreeNode<K, V> *node = _root;
        std::optional<V> candidate;
        while (node)
        {
            const int val = iter.cmp(node->segment);
            if (val > 0)
            {
                // left
                node = node->left;
            }
            else if (val < 0)
            {
                // right
                node = node->right;
            }
            else if (iter.hasNext())
            {
                // mid
                iter.next();
                // 基准 `Undef.unwrap(node.value) || candidate`（JS 真值判断），见文件头
                const std::optional<V> nodeValue = Undef::unwrap(node->value);
                if (nodeValue)
                {
                    candidate = nodeValue;
                }
                node = node->mid;
            }
            else
            {
                break;
            }
        }
        if (node)
        {
            const std::optional<V> nodeValue = Undef::unwrap(node->value);
            if (nodeValue)
            {
                return nodeValue;
            }
        }
        return candidate;
    }

    std::optional<std::vector<std::pair<K, V>>> findSuperstr(const K &key) const
    {
        const std::optional<std::variant<V, std::vector<std::pair<K, V>>>> result = _findSuperstrOrElement(key, false);
        if (!result)
        {
            return std::nullopt;
        }
        if (std::holds_alternative<std::vector<std::pair<K, V>>>(*result))
        {
            return std::get<std::vector<std::pair<K, V>>>(*result);
        }
        return std::nullopt; // allowValue = false 时不会出现 V
    }

    bool hasElementOrSubtree(const K &key) const { return _findSuperstrOrElement(key, true).has_value(); }

    void forEach(const std::function<void(const V &, const K &)> &callback) const
    {
        for (const std::pair<K, V> &entry : entries())
        {
            callback(entry.second, entry.first);
        }
    }

    // 基准 `*[Symbol.iterator]()`，见文件头
    std::vector<std::pair<K, V>> entries() const { return _entries(_root); }

    // for debug/testing
    bool _isBalanced() const
    {
        const std::function<bool(const TernarySearchTreeNode<K, V> *)> nodeIsBalanced =
            [&nodeIsBalanced](const TernarySearchTreeNode<K, V> *node) -> bool {
            if (!node)
            {
                return true;
            }
            const int bf = node->balanceFactor();
            if (bf < -1 || bf > 1)
            {
                return false;
            }
            return nodeIsBalanced(node->left) && nodeIsBalanced(node->right);
        };
        return nodeIsBalanced(_root);
    }

private:
    TernarySearchTreeNode<K, V> *_getNode(const K &key) const
    {
        IKeyIterator<K> &iter = _iter->reset(key);
        TernarySearchTreeNode<K, V> *node = _root;
        while (node)
        {
            const int val = iter.cmp(node->segment);
            if (val > 0)
            {
                // left
                node = node->left;
            }
            else if (val < 0)
            {
                // right
                node = node->right;
            }
            else if (iter.hasNext())
            {
                // mid
                iter.next();
                node = node->mid;
            }
            else
            {
                break;
            }
        }
        return node;
    }

    void _delete(const K &key, bool superStr)
    {
        IKeyIterator<K> &iter = _iter->reset(key);
        std::vector<std::pair<Dir, TernarySearchTreeNode<K, V> *>> stack;
        TernarySearchTreeNode<K, V> *node = _root;

        // find node
        while (node)
        {
            const int val = iter.cmp(node->segment);
            if (val > 0)
            {
                // left
                stack.emplace_back(Dir::Left, node);
                node = node->left;
            }
            else if (val < 0)
            {
                // right
                stack.emplace_back(Dir::Right, node);
                node = node->right;
            }
            else if (iter.hasNext())
            {
                // mid
                iter.next();
                stack.emplace_back(Dir::Mid, node);
                node = node->mid;
            }
            else
            {
                break;
            }
        }

        if (!node)
        {
            // node not found
            return;
        }

        if (superStr)
        {
            // removing children, reset height
            delete node->left;
            delete node->mid;
            delete node->right;
            node->left = nullptr;
            node->mid = nullptr;
            node->right = nullptr;
            node->height = 1;
        }
        else
        {
            // removing element
            node->key.reset();
            node->value.reset();
        }

        // BST node removal
        if (!node->mid && !node->value)
        {
            if (node->left && node->right)
            {
                // full node
                // replace deleted-node with the min-node of the right branch.
                // If there is no true min-node leave things as they are
                std::vector<std::pair<Dir, TernarySearchTreeNode<K, V> *>> stack2;
                stack2.emplace_back(Dir::Right, node);
                TernarySearchTreeNode<K, V> *const min = _min(node->right, stack2);

                if (min->key)
                {
                    node->key = min->key;
                    node->value = min->value;
                    node->segment = min->segment;

                    // remove NODE (inorder successor can only have right child)
                    TernarySearchTreeNode<K, V> *const newChild = min->right;
                    if (stack2.size() > 1)
                    {
                        const std::pair<Dir, TernarySearchTreeNode<K, V> *> &top = stack2.back();
                        switch (top.first)
                        {
                            case Dir::Left: top.second->left = newChild; break;
                            case Dir::Mid: (foundation::assert)(false); break;
                            case Dir::Right: (foundation::assert)(false); break;
                        }
                    }
                    else
                    {
                        node->right = newChild;
                    }

                    // balance right branch and UPDATE parent pointer for stack
                    TernarySearchTreeNode<K, V> *const newChild2 = _balanceByStack(stack2);
                    if (!stack.empty())
                    {
                        const std::pair<Dir, TernarySearchTreeNode<K, V> *> &top = stack.back();
                        switch (top.first)
                        {
                            case Dir::Left: top.second->left = newChild2; break;
                            case Dir::Mid: top.second->mid = newChild2; break;
                            case Dir::Right: top.second->right = newChild2; break;
                        }
                    }
                    else
                    {
                        _root = newChild2;
                    }
                }
            }
            else
            {
                // empty or half empty
                TernarySearchTreeNode<K, V> *const newChild = node->left ? node->left : node->right;
                if (!stack.empty())
                {
                    const std::pair<Dir, TernarySearchTreeNode<K, V> *> &top = stack.back();
                    switch (top.first)
                    {
                        case Dir::Left: top.second->left = newChild; break;
                        case Dir::Mid: top.second->mid = newChild; break;
                        case Dir::Right: top.second->right = newChild; break;
                    }
                }
                else
                {
                    _root = newChild;
                }
            }
        }

        // AVL balance
        TernarySearchTreeNode<K, V> *const balanced = _balanceByStack(stack);
        _root = balanced ? balanced : _root;
    }

    TernarySearchTreeNode<K, V> *_min(TernarySearchTreeNode<K, V> *node,
                                      std::vector<std::pair<Dir, TernarySearchTreeNode<K, V> *>> &stack)
    {
        while (node->left)
        {
            stack.emplace_back(Dir::Left, node);
            node = node->left;
        }
        return node;
    }

    TernarySearchTreeNode<K, V> *_balanceByStack(std::vector<std::pair<Dir, TernarySearchTreeNode<K, V> *>> &stack)
    {
        for (int i = static_cast<int>(stack.size()) - 1; i >= 0; i--)
        {
            TernarySearchTreeNode<K, V> *const node = stack[static_cast<size_t>(i)].second;

            node->updateHeight();
            const int bf = node->balanceFactor();
            if (bf > 1)
            {
                // right heavy
                if (node->right->balanceFactor() >= 0)
                {
                    // right, right -> rotate left
                    stack[static_cast<size_t>(i)].second = node->rotateLeft();
                }
                else
                {
                    // right, left -> double rotate
                    node->right = node->right->rotateRight();
                    stack[static_cast<size_t>(i)].second = node->rotateLeft();
                }
            }
            else if (bf < -1)
            {
                // left heavy
                if (node->left->balanceFactor() <= 0)
                {
                    // left, left -> rotate right
                    stack[static_cast<size_t>(i)].second = node->rotateRight();
                }
                else
                {
                    // left, right -> double rotate
                    node->left = node->left->rotateLeft();
                    stack[static_cast<size_t>(i)].second = node->rotateRight();
                }
            }

            // patch path to parent
            if (i > 0)
            {
                switch (stack[static_cast<size_t>(i) - 1].first)
                {
                    case Dir::Left:
                        stack[static_cast<size_t>(i) - 1].second->left = stack[static_cast<size_t>(i)].second;
                        break;
                    case Dir::Right:
                        stack[static_cast<size_t>(i) - 1].second->right = stack[static_cast<size_t>(i)].second;
                        break;
                    case Dir::Mid:
                        stack[static_cast<size_t>(i) - 1].second->mid = stack[static_cast<size_t>(i)].second;
                        break;
                }
            }
            else
            {
                return stack[0].second;
            }
        }

        return nullptr; // 基准 `return undefined`
    }

    std::optional<std::variant<V, std::vector<std::pair<K, V>>>> _findSuperstrOrElement(const K &key,
                                                                                        bool allowValue) const
    {
        IKeyIterator<K> &iter = _iter->reset(key);
        TernarySearchTreeNode<K, V> *node = _root;
        while (node)
        {
            const int val = iter.cmp(node->segment);
            if (val > 0)
            {
                // left
                node = node->left;
            }
            else if (val < 0)
            {
                // right
                node = node->right;
            }
            else if (iter.hasNext())
            {
                // mid
                iter.next();
                node = node->mid;
            }
            else
            {
                // collect
                if (!node->mid)
                {
                    if (allowValue)
                    {
                        const std::optional<V> nodeValue = Undef::unwrap(node->value);
                        if (!nodeValue)
                        {
                            return std::nullopt;
                        }
                        return std::variant<V, std::vector<std::pair<K, V>>>(*nodeValue);
                    }
                    else
                    {
                        return std::nullopt;
                    }
                }
                else
                {
                    return std::variant<V, std::vector<std::pair<K, V>>>(_entries(node->mid));
                }
            }
        }
        return std::nullopt;
    }

    std::vector<std::pair<K, V>> _entries(TernarySearchTreeNode<K, V> *node) const
    {
        std::vector<std::pair<K, V>> result;
        _dfsEntries(node, result);
        return result;
    }

    void _dfsEntries(TernarySearchTreeNode<K, V> *node, std::vector<std::pair<K, V>> &bucket) const
    {
        // DFS
        if (!node)
        {
            return;
        }
        if (node->left)
        {
            _dfsEntries(node->left, bucket);
        }
        if (node->value)
        {
            bucket.emplace_back(*node->key, *node->value);
        }
        if (node->mid)
        {
            _dfsEntries(node->mid, bucket);
        }
        if (node->right)
        {
            _dfsEntries(node->right, bucket);
        }
    }

    std::unique_ptr<IKeyIterator<K>> _iter;
    TernarySearchTreeNode<K, V> *_root = nullptr;
};

} // namespace nextpilot::plotscope::base
