#pragma once

// 对位 VSCode `src/vs/base/common/history.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`IHistory<T>`（history.ts:10）、`HistoryNavigator<T>`（:21）、
// `HistoryNode<T>`（:112）、`HistoryNavigator2<T>`（:118）。
//
// 承载差异（如实标注）：
//   - 基准可选成员 `replace?(t: T[]): void` 与 `readonly onDidChange?: Event<string[]>` 是
//     “成员可能不存在”；C++ 没有这种可选成员，落成带默认实现的可覆写成员：`replace()` 返回
//     `std::optional<std::function<...>>`（空 = 基准的“不存在”），`onDidChange()` 返回
//     `std::optional<Event<...>>`（空 = 不存在）。
//   - 基准 `delete(t: T): boolean` 的 `delete` 是 C++ 关键字，沿本仓 collections.h 已登记的
//     同一处置改名 `remove`，签名与语义不变。
//   - 基准构造默认值 `_history: IHistory<T> = new Set()` 在 C++ 无匿名集合实例可用：默认走
//     内部 `_defaultElements`（`std::vector<T>`），故不新增具名类型。
//   - 基准 `_navigator!: ArrayNavigator<T>` 是 definite assignment（构造尾部赋值），C++ 落
//     `std::optional<ArrayNavigator<T>>`，空 = 尚未赋值。
//   - 基准 `forEach(callbackfn, thisArg?)` 的 `thisArg` 在 C++ 无对应（`std::function` 靠捕获
//     持有 this），故省略该参数。
//   - `HistoryNavigator2` 的 `identityFn` 基准返回 `unknown`（作 Map 键）；本仓 `SetWithKey`
//     已把 `toKey` 收窄为 `QString`，故此处同宽收窄为 `std::function<QString(const T&)>`。
//   - 基准 `*[Symbol.iterator]()` 是语言级生成器协议，C++ 无对应协议；不承载迭代，调用方
//     按需自 `head` 顺序取值（如实缺失，非退化实现）。

#include "base/common/collections.h"
#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "base/common/navigator.h"

#include <QString>
#include <QVariant>

#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

namespace nextpilot::plotscope::base {

// history.ts:10 `export interface IHistory<T>`
template <typename T> class IHistory
{
public:
    virtual ~IHistory() = default;

    // 基准 `delete(t: T): boolean`（C++ 关键字，改名 remove，见文件头）
    virtual bool remove(const T &t) = 0;
    virtual IHistory<T> &add(const T &t) = 0;
    virtual bool has(const T &t) const = 0;
    virtual void clear() = 0;
    virtual void
    forEach(const std::function<void(const T &value, const T &value2, const std::vector<T> &set)> &callbackfn) = 0;

    // 基准 `replace?(t: T[]): void`：返回空 = 该成员不存在（见文件头）
    virtual std::optional<std::function<void(const std::vector<T> &)>> replace() { return std::nullopt; }

    // 基准 `readonly onDidChange?: Event<string[]>`：返回空 = 该成员不存在（见文件头）
    virtual std::optional<foundation::Event<std::vector<QString>>> onDidChange() const { return std::nullopt; }
};

// history.ts:21 `export class HistoryNavigator<T> implements INavigator<T>`
template <typename T> class HistoryNavigator : public INavigator<T>
{
private:
    IHistory<T> *_history;           // 基准 `private _history: IHistory<T>`（默认 new Set() → _defaultElements）
    std::vector<T> _defaultElements; // 默认 `new Set()` 的 C++ 承载
    int _limit;                      // 基准 `private _limit: number`
    std::optional<ArrayNavigator<T>> _navigator; // 基准 `private _navigator!: ArrayNavigator<T>`
    std::unique_ptr<IDisposable> _disposable;    // 基准 `private _disposable: IDisposable | undefined`

    // 基准 `private get _elements(): T[]`
    std::vector<T> _elements() const
    {
        if (!this->_history)
        {
            return this->_defaultElements;
        }

        std::vector<T> elements;
        this->_history->forEach([&elements](const T &e, const T &, const std::vector<T> &) { elements.push_back(e); });
        return elements;
    }

    // 基准 `private _onChange()`
    void _onChange()
    {
        this->_reduceToLimit();
        const std::vector<T> elements = this->_elements();
        // 基准 `new ArrayNavigator(elements, 0, elements.length, elements.length)`
        this->_navigator.emplace(elements, 0, static_cast<int>(elements.size()), static_cast<int>(elements.size()));
    }

    // 基准 `private _reduceToLimit()`
    void _reduceToLimit()
    {
        const std::vector<T> data = this->_elements();
        if (static_cast<int>(data.size()) > this->_limit)
        {
            const std::vector<T> replaceValue(data.end() - this->_limit, data.end());
            const auto replaceFn = this->_history ? this->_history->replace()
                                                  : std::optional<std::function<void(const std::vector<T> &)>>();
            if (replaceFn)
            {
                (*replaceFn)(replaceValue);
            }
            else
            {
                // 基准 `this._history = new Set(replaceValue)`
                this->_history = nullptr;
                this->_defaultElements = replaceValue;
            }
        }
    }

    // 基准 `private _currentPosition(): number`
    int _currentPosition()
    {
        const std::optional<T> currentElement = this->_navigator ? this->_navigator->current() : std::nullopt;
        if (!currentElement)
        {
            return -1;
        }

        const std::vector<T> elements = this->_elements();
        for (size_t i = 0; i < elements.size(); ++i)
        {
            if (elements[i] == *currentElement)
            {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

public:
    explicit HistoryNavigator(IHistory<T> *history = nullptr, int limit = 10) : _history(history), _limit(limit)
    {
        this->_onChange();
        if (this->_history)
        {
            // 基准 `if (this._history.onDidChange) { this._disposable = this._history.onDidChange(() => this._onChange()); }`
            if (const auto onDidChange = this->_history->onDidChange())
            {
                this->_disposable = (*onDidChange)([this](const std::vector<QString> &) { this->_onChange(); });
            }
        }
    }

    // history.ts:35 `public getHistory(): T[]`
    std::vector<T> getHistory() const { return this->_elements(); }

    // history.ts:39 `public add(t: T)`
    void add(const T &t)
    {
        if (this->_history)
        {
            this->_history->remove(t);
            this->_history->add(t);
        }
        else
        {
            for (auto it = this->_defaultElements.begin(); it != this->_defaultElements.end(); ++it)
            {
                if (*it == t)
                {
                    this->_defaultElements.erase(it);
                    break;
                }
            }
            this->_defaultElements.push_back(t);
        }
        this->_onChange();
    }

    // history.ts:45 `public next(): T | null`
    std::optional<T> next() override { return this->_navigator->next(); }

    // history.ts:50 `public previous(): T | null`
    std::optional<T> previous() override
    {
        if (this->_currentPosition() != 0)
        {
            return this->_navigator->previous();
        }
        return std::nullopt;
    }

    // history.ts:57 `public current(): T | null`
    std::optional<T> current() override { return this->_navigator->current(); }

    // history.ts:61 `public first(): T | null`
    std::optional<T> first() override { return this->_navigator->first(); }

    // history.ts:65 `public last(): T | null`
    std::optional<T> last() override { return this->_navigator->last(); }

    // history.ts:69 `public isFirst(): boolean`
    bool isFirst() { return this->_currentPosition() == 0; }

    // history.ts:73 `public isLast(): boolean`
    bool isLast()
    {
        const std::vector<T> elements = this->_elements();
        return this->_currentPosition() >= static_cast<int>(elements.size()) - 1;
    }

    // history.ts:77 `public isNowhere(): boolean`
    bool isNowhere() { return !this->_navigator || !this->_navigator->current().has_value(); }

    // history.ts:81 `public has(t: T): boolean`
    bool has(const T &t) const
    {
        if (this->_history)
        {
            return this->_history->has(t);
        }
        for (const T &element : this->_defaultElements)
        {
            if (element == t)
            {
                return true;
            }
        }
        return false;
    }

    // history.ts:85 `public clear(): void`
    void clear()
    {
        if (this->_history)
        {
            this->_history->clear();
        }
        else
        {
            this->_defaultElements.clear();
        }
        this->_onChange();
    }

    // history.ts:104 `public dispose(): void`
    void dispose()
    {
        if (this->_disposable)
        {
            this->_disposable->dispose();
            this->_disposable.reset();
        }
    }
};

// history.ts:112 `interface HistoryNode<T>`
template <typename T> struct HistoryNode
{
    T value;
    std::shared_ptr<HistoryNode<T>> previous;
    std::shared_ptr<HistoryNode<T>> next;
};

// history.ts:118 `export class HistoryNavigator2<T>`
template <typename T> class HistoryNavigator2
{
private:
    // 声明次序按 C++ 初始化依赖排（identityFn 必须先于引用它的 valueSet 构造）；
    // 基准字段次序为 valueSet/head/tail/cursor/_size/capacity/identityFn，语义不受影响。
    int capacity;
    std::function<QString(const T &)> identityFn;
    SetWithKey<T> valueSet;
    std::shared_ptr<HistoryNode<T>> head;
    std::shared_ptr<HistoryNode<T>> tail;
    std::shared_ptr<HistoryNode<T>> cursor;
    int _size;

    // 基准 `private _deleteFromList(value: T): void`
    void _deleteFromList(const T &value)
    {
        std::shared_ptr<HistoryNode<T>> temp = this->head;

        const QString valueKey = this->identityFn(value);
        while (temp && temp != this->tail)
        {
            if (this->identityFn(temp->value) == valueKey)
            {
                if (temp == this->head)
                {
                    this->head = this->head->next;
                    this->head->previous = nullptr;
                }
                else
                {
                    temp->previous->next = temp->next;
                    temp->next->previous = temp->previous;
                }

                this->_size--;
            }

            temp = temp->next;
        }
    }

public:
    // history.ts:125 `constructor(history: readonly T[], private capacity: number = 10, private identityFn: (t: T) => unknown = t => t)`
    explicit HistoryNavigator2(const std::vector<T> &history, int capacity = 10,
                               std::function<QString(const T &)> identityFn = nullptr)
        : capacity(capacity),
          // 基准默认 `t => t`：本仓 `SetWithKey` 的键是 QString，故以值转字符串对位
          identityFn(identityFn ? identityFn : std::function<QString(const T &)>([](const T &t) {
              return QVariant::fromValue(t).toString();
          })),
          valueSet(std::vector<T>{history.empty() ? T() : history.front()},
                   [this](const T &t) { return this->identityFn(t); })
    {
        // 基准 `if (history.length < 1) throw new Error('not supported');`
        if (history.size() < 1)
        {
            throw std::runtime_error("not supported");
        }

        this->_size = 1;
        this->head = this->tail = this->cursor = std::make_shared<HistoryNode<T>>(HistoryNode<T>{
            history.front(),
            nullptr,
            nullptr,
        });

        for (size_t i = 1; i < history.size(); i++)
        {
            this->add(history[i]);
        }
    }

    // history.ts:137 `get size(): number`
    int size() const { return this->_size; }

    // history.ts:139 `add(value: T): void`
    void add(const T &value)
    {
        auto node = std::make_shared<HistoryNode<T>>(HistoryNode<T>{value, this->tail, nullptr});

        this->tail->next = node;
        this->tail = node;
        this->cursor = this->tail;
        this->_size++;

        if (this->valueSet.has(value))
        {
            this->_deleteFromList(value);
        }
        else
        {
            this->valueSet.add(value);
        }

        while (this->_size > this->capacity)
        {
            this->valueSet.remove(this->head->value);

            this->head = this->head->next;
            this->head->previous = nullptr;
            this->_size--;
        }
    }

    // history.ts:165 `replaceLast(value: T): T`
    T replaceLast(const T &value)
    {
        if (this->identityFn ? this->identityFn(this->tail->value) == this->identityFn(value)
                             : this->tail->value == value)
        {
            return value;
        }

        const T oldValue = this->tail->value;
        this->valueSet.remove(oldValue);
        this->tail->value = value;

        if (this->valueSet.has(value))
        {
            this->_deleteFromList(value);
        }
        else
        {
            this->valueSet.add(value);
        }

        return oldValue;
    }

    // history.ts:182 `prepend(value: T): void`
    void prepend(const T &value)
    {
        if (this->_size == this->capacity || this->valueSet.has(value))
        {
            return;
        }

        auto node = std::make_shared<HistoryNode<T>>(HistoryNode<T>{value, nullptr, this->head});

        this->head->previous = node;
        this->head = node;
        this->_size++;

        this->valueSet.add(value);
    }

    // history.ts:201 `isAtEnd(): boolean`
    bool isAtEnd() { return this->cursor == this->tail; }

    // history.ts:205 `current(): T`
    T current() const { return this->cursor->value; }

    // history.ts:209 `previous(): T`
    T previous()
    {
        if (this->cursor->previous)
        {
            this->cursor = this->cursor->previous;
        }

        return this->cursor->value;
    }

    // history.ts:216 `next(): T`
    T next()
    {
        if (this->cursor->next)
        {
            this->cursor = this->cursor->next;
        }

        return this->cursor->value;
    }

    // history.ts:224 `has(t: T): boolean`
    bool has(const T &t) const { return this->valueSet.has(t); }

    // history.ts:228 `resetCursor(): T`
    T resetCursor()
    {
        this->cursor = this->tail;
        return this->cursor->value;
    }
};

} // namespace nextpilot::plotscope::base
