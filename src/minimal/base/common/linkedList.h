#pragma once

// 对位 VSCode `src/vs/base/common/linkedList.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件已搬：
//   - `Node`（linkedList.ts:8-24）
//   - `LinkedList`（:26-149）：`size`、`isEmpty`、`clear`、`unshift`、`push`、`_insert`、
//     `shift`、`pop`、`peek`、`_remove`
//
// 语言承载差异（如实标注）：
//   - 基准用 `Node.Undefined` 单例哨兵表示「无节点」，C++ 用空指针 `nullptr` 承载，
//     故未定义 `Node::Undefined`。
//   - 基准 `unshift` / `push` 返回 `() => void` 的摘除闭包 → 返回同一语义的 `std::function<void()>`
//     （内含 `didRemove` 一次性标记，重复调用为空操作，与基准一致）。
//   - 基准 `shift` / `pop` / `peek` 返回 `E | undefined` → `std::optional<E>`。
//   - 基准 `[Symbol.iterator]` 是 generator，C++ 由 `values()` 立即求值返回 `std::vector<E>`
//     （节点顺序为从头到尾，与基准迭代序一致）。
//   - `LinkedList` 拥有节点裸指针，禁拷贝构造与拷贝赋值（基准无该语义，属 C++ 必需的所有权约束）。

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::base {

// linkedList.ts:8 `class Node<E>`
template <typename E> class Node
{
public:
    explicit Node(const E &element) : element(element) {}

    E element;
    Node *next = nullptr;
    Node *prev = nullptr;
};

// linkedList.ts:26 `export class LinkedList<E>`
template <typename E> class LinkedList
{
public:
    LinkedList() = default;
    ~LinkedList() { clear(); }

    LinkedList(const LinkedList &) = delete;
    LinkedList &operator=(const LinkedList &) = delete;

    size_t size() const { return _size; }

    bool isEmpty() const { return _first == nullptr; }

    void clear()
    {
        Node<E> *node = _first;
        while (node != nullptr)
        {
            Node<E> *next = node->next;
            node->prev = nullptr;
            node->next = nullptr;
            delete node;
            node = next;
        }

        _first = nullptr;
        _last = nullptr;
        _size = 0;
    }

    std::function<void()> unshift(const E &element) { return _insert(element, false); }

    std::function<void()> push(const E &element) { return _insert(element, true); }

    std::optional<E> shift()
    {
        if (_first == nullptr)
        {
            return std::nullopt;
        }
        const E result = _first->element;
        _remove(_first);
        return result;
    }

    std::optional<E> pop()
    {
        if (_last == nullptr)
        {
            return std::nullopt;
        }
        const E result = _last->element;
        _remove(_last);
        return result;
    }

    std::optional<E> peek() const
    {
        if (_last == nullptr)
        {
            return std::nullopt;
        }
        return _last->element;
    }

    std::vector<E> values() const
    {
        std::vector<E> result;
        result.reserve(_size);
        for (Node<E> *node = _first; node != nullptr; node = node->next)
        {
            result.push_back(node->element);
        }
        return result;
    }

private:
    // linkedList.ts:66 `private _insert(element, atTheEnd): () => void`
    std::function<void()> _insert(const E &element, bool atTheEnd)
    {
        auto *newNode = new Node<E>(element);
        if (_first == nullptr)
        {
            _first = newNode;
            _last = newNode;
        }
        else if (atTheEnd)
        {
            // push
            Node<E> *oldLast = _last;
            _last = newNode;
            newNode->prev = oldLast;
            oldLast->next = newNode;
        }
        else
        {
            // unshift
            Node<E> *oldFirst = _first;
            _first = newNode;
            newNode->next = oldFirst;
            oldFirst->prev = newNode;
        }
        _size += 1;

        bool didRemove = false;
        return [this, newNode, didRemove]() mutable {
            if (!didRemove)
            {
                didRemove = true;
                this->_remove(newNode);
            }
        };
    }

    // linkedList.ts:120 `private _remove(node): void`
    void _remove(Node<E> *node)
    {
        if (node->prev != nullptr && node->next != nullptr)
        {
            // middle
            Node<E> *anchor = node->prev;
            anchor->next = node->next;
            node->next->prev = anchor;
        }
        else if (node->prev == nullptr && node->next == nullptr)
        {
            // only node
            _first = nullptr;
            _last = nullptr;
        }
        else if (node->next == nullptr)
        {
            // last
            _last = _last->prev;
            _last->next = nullptr;
        }
        else if (node->prev == nullptr)
        {
            // first
            _first = _first->next;
            _first->prev = nullptr;
        }

        // done
        delete node;
        _size -= 1;
    }

    Node<E> *_first = nullptr;
    Node<E> *_last = nullptr;
    size_t _size = 0;
};

} // namespace nextpilot::plotscope::base
