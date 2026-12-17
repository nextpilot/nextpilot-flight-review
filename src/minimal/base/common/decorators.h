#pragma once

// 对位 VSCode `src/vs/base/common/decorators.ts`（1.148.0，commit 661626d0）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
//
// 逐成员对位清单（基准行号 → 本仓符号）：
//   :6 createDecorator、:27 memoize、:61 IDebounceReducer、:65 debounce、:90 throttle。
//
// 承载差异：
//   1. 基准三个导出都是方法装饰器（`MethodDecorator`）：靠 `TypedPropertyDescriptor` 把
//      被装饰对象上的方法替换成包装体，并把状态挂在 `this` 的 `$debounce$*` / `$throttle$*`
//      属性上。C++ 没有装饰器与属性描述符，装饰器工厂落成「包装可调用对象」的函数：返回的
//      `std::function` 就是包装体，状态放进闭包，调用方按需为每个对象各持一个。
//      `createDecorator`（:6）是这条流水线的共用骨架，自身不导出、也不产生可调用结果，
//      无 C++ 对应，不承载。
//   2. 基准 `(...args: any[])` 落 `std::vector<QVariant>`：JS 的 any 在 C++ 只有 QVariant 一种
//      载体，与 hotReload.h 对 `Record<string, unknown>` 的口径一致。
//   3. 基准 `reduce` 的首参类型写的是 T，但首次调用时运行期是 undefined（`if (!this[resultKey])`）；
//      C++ 用 `std::optional<T>` 把这个「尚未有值」显式化。
//   4. `setTimeout` / `clearTimeout` 落 `QTimer::singleShot` + 代次计数（同 paging.h 的做法：
//      基准 clearTimeout 让旧回调不再执行，此处让旧回调因代次不符直接返回）。定时器需要
//      Qt 事件循环，调用方须在带事件循环的线程上使用包装体。
//   5. `memoize` 的 `fn.length !== 0` 告警要读运行期形参个数，C++ 取不到，略去该告警；
//      零参约定改为调用契约定死。
//   6. `throttle` 的立即执行与延迟执行都以 `[this[resultKey]]` 单参调用原方法体，且该值可能为
//      undefined；C++ 的包装体形参是具体类型，无处安放 undefined，故无归约值的那一次不调用原方法体。
//   7. 文件末尾 `export { cancelPreviousCalls } from './decorators/cancelPreviousCalls.js'`（:131）
//      是另一个文件的转出，不属于本文件成员，本批不搬。
//   8. 泛参 `R` 是被归约值的类型，须能存进 `std::optional`；基准的 `T` 在没有 reducer 时可以是
//      unknown（void）这种「没有值」的类型，C++ 的 optional 无处安放，故要求 R 是值类型。

#include <QDateTime>
#include <QString>
#include <QTimer>
#include <QVariant>

#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 decorators.ts:61 `export interface IDebounceReducer<T>`：
// `(previousValue: T, ...args: any[]) => T`。首参三态见文件头第 3 条。
template <typename T>
using IDebounceReducer = std::function<T(const std::optional<T> &previousValue, const std::vector<QVariant> &args)>;

// 对位 decorators.ts:27 memoize：零参方法算一次、之后走缓存。
// 基准把结果写在 `this` 的 `$memoize$<key>` 上；C++ 落在包装体的闭包里。
template <typename R> std::function<R()> memoize(const std::function<R()> &fn)
{
    auto cached = std::make_shared<std::optional<R>>();

    return [cached, fn]() -> R {
        if (!cached->has_value())
        {
            *cached = fn();
        }

        return cached->value();
    };
}

// 对位 decorators.ts:65 debounce<T>(delay, reducer?, initialValueProvider?)。
// 连续调用只让最后一次落地：每次调用推进代次，前一次排定的回调到点后发现代次不符即返回。
template <typename R, typename... A>
std::function<void(A...)> debounce(int delay, const std::function<void(A...)> &fn,
                                   const std::optional<IDebounceReducer<R>> &reducer = std::nullopt,
                                   const std::optional<std::function<R()>> &initialValueProvider = std::nullopt)
{
    auto result = std::make_shared<std::optional<R>>();
    auto generation = std::make_shared<std::uint64_t>(0);

    return [result, generation, fn, reducer, initialValueProvider, delay](A... args) {
        if (!result->has_value() && initialValueProvider)
        {
            *result = (*initialValueProvider)();
        }

        // 对位基准 `clearTimeout(this[timerKey])`
        const std::uint64_t pending = ++*generation;

        if (reducer)
        {
            *result = (*reducer)(*result, std::vector<QVariant>{QVariant::fromValue(args)...});
        }

        // 本次调用的实参要在定时器里原样重放：包成 tuple 带进回调（参数包不能在捕获式里展开）。
        auto stored = std::make_tuple(args...);

        QTimer::singleShot(
            delay, [result, generation, pending, fn, reducer, initialValueProvider, stored = std::move(stored)]() {
                if (*generation != pending)
                {
                    return;
                }

                std::apply(
                    [&](const auto &...storedArgs) {
                        if constexpr (sizeof...(A) == 1)
                        {
                            if (reducer)
                            {
                                // 基准 reducer 存在时以归约值单参调用原方法体
                                fn(result->value());
                            }
                            else
                            {
                                fn(storedArgs...);
                            }
                        }
                        else
                        {
                            fn(storedArgs...);
                        }
                    },
                    stored);

                if (initialValueProvider)
                {
                    *result = (*initialValueProvider)();
                }
                else
                {
                    result->reset();
                }
            });
    };
}

// 对位 decorators.ts:90 throttle<T>(delay, reducer?, initialValueProvider?)。
// 首次立即执行，间隔内的调用只参与归约，等窗口结束再补一次。
template <typename R, typename... A>
std::function<void(A...)> throttle(int delay, const std::function<void(A...)> &fn,
                                   const std::optional<IDebounceReducer<R>> &reducer = std::nullopt,
                                   const std::optional<std::function<R()>> &initialValueProvider = std::nullopt)
{
    static_assert(sizeof...(A) == 1, "基准 throttle 以归约值（或初始值）单参调用原方法体，包装体须只有一个形参");

    auto result = std::make_shared<std::optional<R>>();
    // 对位基准 `this[lastRunKey] = -Number.MAX_VALUE`
    auto lastRun = std::make_shared<double>(-std::numeric_limits<double>::max());
    auto pending = std::make_shared<bool>(false);

    return [result, lastRun, pending, fn, reducer, initialValueProvider, delay](A... args) {
        if (!result->has_value() && initialValueProvider)
        {
            *result = (*initialValueProvider)();
        }

        if (reducer)
        {
            *result = (*reducer)(*result, std::vector<QVariant>{QVariant::fromValue(args)...});
        }

        if (*pending)
        {
            return;
        }

        // 对位基准 `Date.now()`
        const double now = static_cast<double>(QDateTime::currentMSecsSinceEpoch());
        const double nextTime = *lastRun + delay;

        // 无归约值时基准传 undefined，C++ 无处安放（见文件头第 6 条）。
        if (!result->has_value())
        {
            return;
        }

        if (nextTime <= now)
        {
            *lastRun = now;
            fn(result->value());
        }
        else
        {
            *pending = true;
            QTimer::singleShot(static_cast<int>(nextTime - now),
                               [result, lastRun, pending, fn, initialValueProvider]() {
                                   *pending = false;
                                   *lastRun = static_cast<double>(QDateTime::currentMSecsSinceEpoch());
                                   if (result->has_value())
                                   {
                                       fn(result->value());
                                   }
                                   if (initialValueProvider)
                                   {
                                       *result = (*initialValueProvider)();
                                   }
                                   else
                                   {
                                       result->reset();
                                   }
                               });
        }
    };
}

} // namespace nextpilot::plotscope::base
