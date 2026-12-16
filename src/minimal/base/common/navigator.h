#pragma once

// 对位 VSCode `src/vs/base/common/navigator.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`INavigator<T>`（navigator.ts:6-12）、`ArrayNavigator<T>`（navigator.ts:14-50）。
//
// 承载差异（如实标注）：
//   - 基准 `INavigator<T>` 是结构化接口，C++ 用只含纯虚函数的抽象类承载（同签名、同语义）。
//   - 基准 `T | null` 用 `std::optional<T>` 承载：`null` 对应空 `optional`。
//   - 基准构造参数默认值依赖前一参数（`end = items.length`、`index = start - 1`），C++ 默认实参
//     不能引用其他参数，故用 `std::optional` 承载这两个缺省并在构造体内解析，解析结果与基准一致。

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

// navigator.ts:6 `export interface INavigator<T>`
template <typename T> class INavigator
{
public:
    virtual ~INavigator() = default;

    virtual std::optional<T> current() = 0;
    virtual std::optional<T> previous() = 0;
    virtual std::optional<T> first() = 0;
    virtual std::optional<T> last() = 0;
    virtual std::optional<T> next() = 0;
};

// navigator.ts:14 `export class ArrayNavigator<T> implements INavigator<T>`
template <typename T> class ArrayNavigator : public INavigator<T>
{
private:
    const std::vector<T> items;

protected:
    int start;
    int end;
    int index;

public:
    explicit ArrayNavigator(std::vector<T> items, int start = 0, std::optional<int> end = std::nullopt,
                            std::optional<int> index = std::nullopt)
        : items(std::move(items)), start(start), end(end.value_or(static_cast<int>(this->items.size()))),
          index(index.value_or(start - 1))
    {
    }

    // navigator.ts:23 `current(): T | null`
    std::optional<T> current() override
    {
        if (index == start - 1 || index == end)
        {
            return std::nullopt;
        }

        return items[static_cast<size_t>(index)];
    }

    // navigator.ts:31 `next(): T | null`
    std::optional<T> next() override
    {
        index = std::min(index + 1, end);
        return current();
    }

    // navigator.ts:36 `previous(): T | null`
    std::optional<T> previous() override
    {
        index = std::max(index - 1, start - 1);
        return current();
    }

    // navigator.ts:41 `first(): T | null`
    std::optional<T> first() override
    {
        index = start;
        return current();
    }

    // navigator.ts:46 `last(): T | null`
    std::optional<T> last() override
    {
        index = end - 1;
        return current();
    }
};

} // namespace nextpilot::plotscope::base
