#pragma once

// 对位 VSCode `src/vs/base/common/prefixTree.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `IPrefixTreeNode`（prefixTree.ts:10）、`WellDefinedPrefixTree`（:22）、
// 模块私有 `bfsIterate`（:233）与 `Node`（:247）。
//
// 语言映射：
//   - `const unset = Symbol('unset')` 的“未设置”哨兵落成 `std::optional` 的空值（`_value` 为 optional），
//     于是 `_value === unset` 的判定就是 `has_value()`。
//   - `Iterable<string>` 键落成 `QStringList`；`Map<string, Node<T>>` 落成 `std::map<QString, std::unique_ptr<Node<T>>>`
//     （C++ 值互含需指针断开递归，`optional` 承载基准 `children?:` 的可空语义），只读语义由 const 接口表达。
//   - generator 成员（`deleteRecursive` / `values` / `bfsIterate`）落成一次性求值的 `std::vector`。
//   - 基准 `IPrefixTreeNode<T>` 是 Node 的结构接口（属性 children/value），C++ 无结构类型与属性访问器，
//     故 `IPrefixTreeNode` 以别名指向唯一实现 `Node<T>`，属性 `value` 落成同名无参 getter + 同名 setter 重载。
//   - 基准的 `Node` / `bfsIterate` 是模块私有符号，与 linkedList.ts 的私有 `Node` 同名：C++ 同一命名空间
//     不能有两个 `Node`，按来源文件分置到子命名空间 `prefixTree`，`WellDefinedPrefixTree` 内以成员别名
//     `Node` 继续使用基准名。
//   - 【强制改名】基准 `delete(key)` 是 C++ 关键字，落成 `remove(key)`（与 SetWithKey.delete 的既有处置一致）。

#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

// prefixTree.ts 的模块私有符号承载处（见头注的语言映射说明）。
namespace prefixTree {

template <typename T> class Node;

// 对位 prefixTree.ts:10 IPrefixTreeNode<T>：树节点的结构接口，C++ 侧唯一实现即 Node<T>。
template <typename T> using IPrefixTreeNode = Node<T>;

// 对位 prefixTree.ts:247 Node<T>。
template <typename T> class Node
{
public:
    // 对位 prefixTree.ts:248 children?: Map<string, Node<T>>
    std::optional<std::map<QString, std::unique_ptr<Node<T>>>> children;

    // 对位 prefixTree.ts:250 Node.value getter：unset 即 undefined。
    std::optional<T> value() const { return _value; }

    // 对位 prefixTree.ts:254 Node.value setter：undefined 即 unset。
    void value(const std::optional<T> &value) { _value = value; }

    // 对位 prefixTree.ts:258 _value: T | typeof unset
    std::optional<T> _value;
};

// 对位 prefixTree.ts:233 bfsIterate<T>(root)：广度遍历（基准为 generator）。
template <typename T> inline std::vector<Node<T> *> bfsIterate(Node<T> &root)
{
    std::vector<Node<T> *> result;
    std::vector<Node<T> *> stack{&root};
    while (!stack.empty())
    {
        Node<T> *node = stack.back();
        stack.pop_back();
        result.push_back(node);

        if (node->children)
        {
            for (auto &entry : *node->children)
            {
                stack.push_back(entry.second.get());
            }
        }
    }
    return result;
}

} // namespace prefixTree

/**
 * A simple prefix tree implementation where a value is stored based on
 * well-defined prefix segments.
 */
// 对位 prefixTree.ts:22 WellDefinedPrefixTree<V>。
template <typename V> class WellDefinedPrefixTree
{
public:
    // 基准名 `Node` 在本类的成员别名（见头注）。
    using Node = prefixTree::Node<V>;

    // 对位 prefixTree.ts:23 root。
    Node root;

    // 对位 prefixTree.ts:27 size getter：不含根节点的树大小。
    int size() const { return _size; }

    // 对位 prefixTree.ts:32 nodes getter：顶层节点。
    std::vector<Node *> nodes()
    {
        std::vector<Node *> result;
        if (!root.children)
        {
            return result;
        }
        for (auto &entry : *root.children)
        {
            result.push_back(entry.second.get());
        }
        return result;
    }

    // 对位 prefixTree.ts:37 entries getter：顶层 (段, 节点) 项。
    std::vector<std::pair<QString, Node *>> entries()
    {
        std::vector<std::pair<QString, Node *>> result;
        if (!root.children)
        {
            return result;
        }
        for (auto &entry : *root.children)
        {
            result.emplace_back(entry.first, entry.second.get());
        }
        return result;
    }

    /**
     * Inserts a new value in the prefix tree.
     * @param onNode - called for each node as we descend to the insertion point,
     * including the insertion point itself.
     */
    // 对位 prefixTree.ts:46 insert(key, value, onNode?)。
    void insert(const QStringList &key, const V &value, const std::function<void(Node &)> &onNode = nullptr)
    {
        this->opNode(key, [&value](Node &node) { node._value = value; }, onNode);
    }

    // 对位 prefixTree.ts:51 mutate(key, mutate)。
    void mutate(const QStringList &key, const std::function<V(const std::optional<V> &)> &mutate)
    {
        this->opNode(key, [&mutate](Node &node) { node._value = mutate(node._value); });
    }

    // 对位 prefixTree.ts:56 mutatePath(key, mutate)：只改路径上的节点。
    void mutatePath(const QStringList &key, const std::function<void(Node &)> &mutate)
    {
        this->opNode(key, [](Node &) {}, mutate);
    }

    // 对位 prefixTree.ts:61 delete(key)：返回被删除节点的值（C++ 关键字强制改名 remove）。
    std::optional<V> remove(const QStringList &key)
    {
        std::optional<std::vector<std::pair<QString, Node *>>> path = this->getPathToKey(key);
        if (!path.has_value())
        {
            return std::nullopt;
        }

        size_t i = path->size() - 1;
        const std::optional<V> value = (*path)[i].second->_value;
        if (!value.has_value())
        {
            return std::nullopt; // not actually a real node
        }

        this->_size--;
        (*path)[i].second->_value = std::nullopt;

        for (; i > 0; i--)
        {
            Node *node = (*path)[i].second;
            const QString &part = (*path)[i].first;
            if ((node->children && !node->children->empty()) || node->_value.has_value())
            {
                break;
            }

            (*path)[i - 1].second->children->erase(part);
        }

        return value;
    }

    // 对位 prefixTree.ts:89 deleteRecursive(key)：返回被删子树内的全部值（基准为 generator）。
    std::vector<V> deleteRecursive(const QStringList &key)
    {
        std::optional<std::vector<std::pair<QString, Node *>>> path = this->getPathToKey(key);
        if (!path.has_value())
        {
            return {};
        }

        Node *subtree = (*path)[path->size() - 1].second;

        // 基准 prefixTree.ts:95-105 从树上 `children.delete` 后，`subtree` 仍由 JS 引用保活；
        // C++ 里 erase 会析构 unique_ptr，故把末端节点的所有权移出本层，遍历期间保活。
        std::unique_ptr<Node> detached;

        // important: run the deletion before we start to yield results, so that
        // it still runs even if the caller doesn't consumer the iterator
        for (int i = static_cast<int>(path->size()) - 1; i > 0; i--)
        {
            Node *parent = (*path)[static_cast<size_t>(i) - 1].second;
            const QString &part = (*path)[static_cast<size_t>(i)].first;
            const auto child = parent->children->find(part);
            if (child == parent->children->end())
            {
                break;
            }

            std::unique_ptr<Node> owned = std::move(child->second);
            parent->children->erase(child);
            if (static_cast<size_t>(i) == path->size() - 1)
            {
                detached = std::move(owned);
            }

            if (parent->children->size() > 0 || parent->_value.has_value())
            {
                break;
            }
        }

        std::vector<V> result;
        for (Node *node : prefixTree::bfsIterate(*subtree))
        {
            if (node->_value.has_value())
            {
                this->_size--;
                result.push_back(*node->_value);
            }
        }

        // special case for the root note
        if (subtree == &this->root)
        {
            this->root._value = std::nullopt;
            this->root.children = std::nullopt;
        }

        return result;
    }

    // 对位 prefixTree.ts:122 find(key)。
    std::optional<V> find(const QStringList &key) const
    {
        const Node *node = &this->root;
        for (const QString &segment : key)
        {
            if (!node->children)
            {
                return std::nullopt;
            }
            const auto next = node->children->find(segment);
            if (next == node->children->end())
            {
                return std::nullopt;
            }

            node = next->second.get();
        }

        return node->_value;
    }

    // 对位 prefixTree.ts:137 hasKeyOrParent(key)。
    bool hasKeyOrParent(const QStringList &key) const
    {
        const Node *node = &this->root;
        for (const QString &segment : key)
        {
            if (!node->children)
            {
                return false;
            }
            const auto next = node->children->find(segment);
            if (next == node->children->end())
            {
                return false;
            }
            if (next->second->_value.has_value())
            {
                return true;
            }

            node = next->second.get();
        }

        return false;
    }

    // 对位 prefixTree.ts:155 hasKeyOrChildren(key)。
    bool hasKeyOrChildren(const QStringList &key) const
    {
        const Node *node = &this->root;
        for (const QString &segment : key)
        {
            if (!node->children)
            {
                return false;
            }
            const auto next = node->children->find(segment);
            if (next == node->children->end())
            {
                return false;
            }

            node = next->second.get();
        }

        return true;
    }

    // 对位 prefixTree.ts:170 hasKey(key)。
    bool hasKey(const QStringList &key) const
    {
        const Node *node = &this->root;
        for (const QString &segment : key)
        {
            if (!node->children)
            {
                return false;
            }
            const auto next = node->children->find(segment);
            if (next == node->children->end())
            {
                return false;
            }

            node = next->second.get();
        }

        return node->_value.has_value();
    }

    // 对位 prefixTree.ts:224 values()：树内全部值（无定义顺序，基准为 generator）。
    std::vector<V> values()
    {
        std::vector<V> result;
        for (Node *node : prefixTree::bfsIterate(this->root))
        {
            if (node->_value.has_value())
            {
                result.push_back(*node->_value);
            }
        }
        return result;
    }

private:
    // 对位 prefixTree.ts:184 getPathToKey(key)。
    std::optional<std::vector<std::pair<QString, Node *>>> getPathToKey(const QStringList &key)
    {
        std::vector<std::pair<QString, Node *>> path{{QString(), &this->root}};
        for (const QString &part : key)
        {
            if (!path.back().second->children)
            {
                return std::nullopt; // node not in tree
            }
            const auto node = path.back().second->children->find(part);
            if (node == path.back().second->children->end())
            {
                return std::nullopt; // node not in tree
            }

            path.emplace_back(part, node->second.get());
        }

        return path;
    }

    // 对位 prefixTree.ts:200 opNode(key, fn, onDescend?)。
    void opNode(const QStringList &key, const std::function<void(Node &)> &fn,
                const std::function<void(Node &)> &onDescend = nullptr)
    {
        Node *node = &this->root;
        for (const QString &part : key)
        {
            if (!node->children)
            {
                node->children.emplace();
                node->children->emplace(part, std::make_unique<Node>());
                node = node->children->find(part)->second.get();
            }
            else if (node->children->find(part) == node->children->end())
            {
                node->children->emplace(part, std::make_unique<Node>());
                node = node->children->find(part)->second.get();
            }
            else
            {
                node = node->children->find(part)->second.get();
            }
            if (onDescend)
            {
                onDescend(*node);
            }
        }

        const int sizeBefore = node->_value.has_value() ? 1 : 0;
        fn(*node);
        const int sizeAfter = node->_value.has_value() ? 1 : 0;
        this->_size += sizeAfter - sizeBefore;
    }

    // 对位 prefixTree.ts:24 _size。
    int _size = 0;
};

} // namespace nextpilot::plotscope::base
