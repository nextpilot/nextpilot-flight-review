#pragma once

// 对位 VSCode `src/vs/base/common/resourceTree.ts`（1.148.0，commit 661626d0）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// 逐成员对位清单（基准行号 → 本仓符号）：
//   :12 IResourceNode、:24 Node、:66 collect、:78 ResourceTree（含 :82 getRoot、:90 collect、
//   :94 isResourceNode、:102 add、:138 delete、:144 _delete、:166 clear、:170 getNode）。
//
// 承载差异：
//   1. 基准 `C = void`（无上下文）落 `std::monostate`，与 glob 的 SegmentMatcher 同口径。
//   2. `readonly children: Iterable<IResourceNode<T, C>>` 落 `std::vector<const IResourceNode<T, C> *>`：
//      基准是 map.values() 的活视图，C++ 每次调用给出当前子节点快照，节点生命周期由树持有。
//   3. `element: T | undefined` 落 `std::optional<T>`；`parent` 落裸指针（只读回指，树持有子节点）。
//   4. `@memoize get name()` 落惰性缓存字段：decorators.h 的 memoize 面向可调用对象，getter 用
//      「算一次」承载，语义等价。
//   5. 基准 `delete(...)` 是 C++ 关键字，沿 collections.h / map.h 已登记的同一处置改名 `remove(...)`；
//      模块私有的 `_delete`（:144）不是关键字，保留基准名。
//   6. `child.element = element`（:125）写的是公开可写字段，落 `element()` 的非 const 重载。
//   7. `paths.posix.basename` 落 `foundation::path::basename`：本仓 path.h 只有一套 POSIX 语义入口。
//   8. `extUri.joinPath(uri, '/a/b')` 的第二参在基准是带前导斜杠的串，本仓 IExtUri 收 QStringList，
//      故按 '/' 切开、丢掉空段再传入。
//   9. `delete`:162 在基准先删节点再取 `child.element`（对象由 JS 引用保活）；C++ 的 shared_ptr 在
//      摘除后可能立即析构，故先取元素再摘除。
//  10. `isResourceNode(obj): obj is IResourceNode` 的 `obj instanceof Node` 落 dynamic_cast：
//      IResourceNode 有虚析构、Node 是 final，判定等价。

#include "base/common/path.h"
#include "base/common/resources.h"
#include "base/common/ternarySearchTree.h"
#include "base/common/uri.h"

#include <QString>
#include <QStringList>

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 resourceTree.ts:12 `export interface IResourceNode<T, C = void>`。
template <typename T, typename C = std::monostate> struct IResourceNode
{
    virtual ~IResourceNode() = default;

    virtual const foundation::URI &uri() const = 0;
    virtual const QString &relativePath() const = 0;
    virtual const QString &name() const = 0;
    virtual const std::optional<T> &element() const = 0;
    virtual std::vector<const IResourceNode<T, C> *> children() const = 0;
    virtual int childrenCount() const = 0;
    virtual const IResourceNode<T, C> *parent() const = 0;
    virtual const C &context() const = 0;
    virtual const IResourceNode<T, C> *get(const QString &childName) const = 0;
};

// 对位 resourceTree.ts:24 `class Node<T, C> implements IResourceNode<T, C>`。
template <typename T, typename C = std::monostate> class Node final : public IResourceNode<T, C>
{
public:
    Node(foundation::URI uri, QString relativePath, C context, std::optional<T> element = std::nullopt,
         const IResourceNode<T, C> *parent = nullptr)
        : m_uri(std::move(uri)), m_relativePath(std::move(relativePath)), m_context(std::move(context)),
          m_element(std::move(element)), m_parent(parent)
    {
    }

    const foundation::URI &uri() const override { return m_uri; }

    const QString &relativePath() const override { return m_relativePath; }

    const std::optional<T> &element() const override { return m_element; }

    // 基准 `child.element = element`（公开可写字段）：非 const 重载承载写入。
    std::optional<T> &element() { return m_element; }

    const IResourceNode<T, C> *parent() const override { return m_parent; }

    const C &context() const override { return m_context; }

    int childrenCount() const override { return static_cast<int>(m_children.size()); }

    std::vector<const IResourceNode<T, C> *> children() const override
    {
        std::vector<const IResourceNode<T, C> *> result;
        result.reserve(m_children.size());
        for (const auto &entry : m_children)
        {
            result.push_back(entry.second.get());
        }
        return result;
    }

    // 对位 `@memoize get name()`：正名只算一次（见文件头第 4 条）。
    const QString &name() const override
    {
        if (!m_name.has_value())
        {
            m_name = foundation::path::basename(m_relativePath);
        }
        return *m_name;
    }

    const Node *get(const QString &path) const override
    {
        const auto it = m_children.find(path);
        return it == m_children.end() ? nullptr : it->second.get();
    }

    Node *get(const QString &path)
    {
        const auto it = m_children.find(path);
        return it == m_children.end() ? nullptr : it->second.get();
    }

    void set(const QString &path, std::shared_ptr<Node> child) { m_children[path] = std::move(child); }

    // 基准 `delete(path)`（C++ 关键字 → remove，见文件头第 5 条）。
    void remove(const QString &path) { m_children.erase(path); }

    void clear() { m_children.clear(); }

private:
    foundation::URI m_uri;
    QString m_relativePath;
    C m_context;
    std::optional<T> m_element;
    const IResourceNode<T, C> *m_parent;
    std::map<QString, std::shared_ptr<Node>> m_children;
    mutable std::optional<QString> m_name;
};

// 对位 resourceTree.ts:66 `function collect<T, C>(node, result: T[]): T[]`。
template <typename T, typename C = std::monostate>
std::vector<T> collect(const IResourceNode<T, C> *node, std::vector<T> &result)
{
    if (node->element().has_value())
    {
        result.push_back(*node->element());
    }

    for (const IResourceNode<T, C> *child : node->children())
    {
        collect(child, result);
    }

    return result;
}

// 对位 resourceTree.ts:78 `export class ResourceTree<T extends NonNullable<unknown>, C>`。
template <typename T, typename C = std::monostate> class ResourceTree
{
public:
    std::shared_ptr<Node<T, C>> root;

    // 对位 :82 `static getRoot(node)`。
    static const IResourceNode<T, C> *getRoot(const IResourceNode<T, C> *node)
    {
        while (node->parent())
        {
            node = node->parent();
        }

        return node;
    }

    // 对位 :90 `static collect(node)`。
    static std::vector<T> collect(const IResourceNode<T, C> *node)
    {
        std::vector<T> result;
        return base::collect(node, result);
    }

    // 对位 :94 `static isResourceNode(obj)`（见文件头第 10 条）。
    static bool isResourceNode(const IResourceNode<T, C> *obj)
    {
        return dynamic_cast<const Node<T, C> *>(obj) != nullptr;
    }

    // 对位 :98 `constructor(context, rootURI = URI.file('/'), extUri = defaultExtUri)`。
    explicit ResourceTree(C context, foundation::URI rootURI = foundation::URI::file(QStringLiteral("/")),
                          const foundation::IExtUri *extUri = &foundation::extUri())
        : root(std::make_shared<Node<T, C>>(rootURI, QString(), std::move(context))), m_extUri(extUri)
    {
    }

    // 对位 :102 `add(uri, element)`。
    void add(const foundation::URI &uri, T element)
    {
        PathIterator iterator(false);
        iterator.reset(keyOf(uri));

        Node<T, C> *node = root.get();
        QString path;

        while (true)
        {
            const QString name = iterator.value();
            path = path + QLatin1Char('/') + name;

            Node<T, C> *child = node->get(name);

            if (!child)
            {
                const std::shared_ptr<Node<T, C>> created = std::make_shared<Node<T, C>>(
                    joinPath(path), path, root->context(),
                    iterator.hasNext() ? std::optional<T>() : std::optional<T>(std::move(element)), node);
                child = created.get();
                node->set(name, created);
            }
            else if (!iterator.hasNext())
            {
                child->element() = std::move(element);
            }

            node = child;

            if (!iterator.hasNext())
            {
                return;
            }

            iterator.next();
        }
    }

    // 对位 :138 `delete(uri)`（C++ 关键字 → remove，见文件头第 5 条）。
    std::optional<T> remove(const foundation::URI &uri)
    {
        PathIterator iterator(false);
        iterator.reset(keyOf(uri));
        return _delete(root.get(), iterator);
    }

    // 对位 :166 `clear()`。
    void clear() { root->clear(); }

    // 对位 :170 `getNode(uri)`。
    const IResourceNode<T, C> *getNode(const foundation::URI &uri) const
    {
        PathIterator iterator(false);
        iterator.reset(keyOf(uri));

        const Node<T, C> *node = root.get();

        while (true)
        {
            const QString name = iterator.value();
            const Node<T, C> *child = node->get(name);

            if (!child || !iterator.hasNext())
            {
                return child;
            }

            node = child;
            iterator.next();
        }
    }

private:
    // 对位 :103 `this.extUri.relativePath(this.root.uri, uri) || uri.path`。
    QString keyOf(const foundation::URI &uri) const
    {
        return m_extUri->relativePath(root->uri(), uri).value_or(uri.path());
    }

    // 对位 :116 `this.extUri.joinPath(this.root.uri, path)`（见文件头第 8 条）。
    foundation::URI joinPath(const QString &path) const
    {
        return m_extUri->joinPath(root->uri(), path.split(QLatin1Char('/'), Qt::SkipEmptyParts));
    }

    // 对位 :144 `private _delete(node, iterator)`。
    std::optional<T> _delete(Node<T, C> *node, PathIterator &iterator)
    {
        const QString name = iterator.value();
        Node<T, C> *child = node->get(name);

        if (!child)
        {
            return std::nullopt;
        }

        if (iterator.hasNext())
        {
            const std::optional<T> result = _delete(child, iterator.next());

            if (result.has_value() && child->childrenCount() == 0)
            {
                node->remove(name);
            }

            return result;
        }

        // 先取元素再摘除（见文件头第 9 条）。
        const std::optional<T> element = child->element();
        node->remove(name);
        return element;
    }

    const foundation::IExtUri *m_extUri;
};

} // namespace nextpilot::plotscope::base
