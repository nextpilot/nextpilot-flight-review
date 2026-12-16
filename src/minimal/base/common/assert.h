// 对位基准 1.148.0 src/vs/base/common/assert.ts（成员与实现逐成员移植并带基准行号）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/errors.h"

#include <QString>
#include <functional>
#include <stdexcept>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位基准 assert.ts:22 ok(value?, message?)：值不真时抛错；有 message 时消息带括号。
// 载体差异：TS 的 `new Error` → C++ std::runtime_error。
inline void ok(bool value, const QString &message = QString())
{
    if (!value)
    {
        throw std::runtime_error((message.isEmpty() ? QStringLiteral("Assertion Failed")
                                                    : QStringLiteral("Assertion failed (%1)").arg(message))
                                     .toStdString());
    }
}

// 对位基准 assert.ts:28 assertNever(value, message = 'Unreachable')：不可达分支。
// 载体差异：TS 返回 never → C++ [[noreturn]]，值本身不参与运行。
template <typename T> [[noreturn]] void assertNever(const T &, const QString &message = QStringLiteral("Unreachable"))
{
    throw std::runtime_error(message.toStdString());
}

// 对位基准 assert.ts:32 softAssertNever(value)：只做静态不可达标注，运行期 no-op。
template <typename T> void softAssertNever(const T &) {}

// 对位基准 assert.ts:44 assert(condition, messageOrError = 'unexpected state')：
// 条件不满足时抛 BugIndicatingError（消息前缀 "Assertion Failed: "）。
// 载体差异：C++ 标准库 assert 是 <cassert> 宏，函数名用括号包裹阻断宏展开；
// TS 的 Error 实参重载不承载（C++ 只收 QString 消息）。
inline void(assert)(bool condition, const QString &messageOrError = QStringLiteral("unexpected state"))
{
    if (!condition)
    {
        throw BugIndicatingError(QStringLiteral("Assertion Failed: %1").arg(messageOrError));
    }
}

// 对位基准 assert.ts:61 softAssert(condition, message = 'Soft Assertion Failed')：
// 断言失败不上抛，交给 onUnexpectedError。
inline void softAssert(bool condition, const QString &message = QStringLiteral("Soft Assertion Failed"))
{
    if (!condition)
    {
        onUnexpectedError(BugIndicatingError(message));
    }
}

// 对位基准 assert.ts:70 assertFn(condition)：condition 无副作用，失败走 onUnexpectedError。
// 载体差异：TS 传 thunk（便于调试时重估）→ C++ 传 std::function，失败时重估一次再上报。
inline void assertFn(const std::function<bool()> &condition)
{
    if (!condition())
    {
        // 重新执行一次 condition 便于调试（基准同款行为）。
        condition();
        onUnexpectedError(BugIndicatingError(QStringLiteral("Assertion Failed")));
    }
}

// 对位基准 assert.ts:78 checkAdjacentItems(items, predicate)：相邻项谓词全过返回 true。
template <typename T, typename F> inline bool checkAdjacentItems(const std::vector<T> &items, F predicate)
{
    size_t i = 0;
    while (i + 1 < items.size())
    {
        if (!predicate(items[i], items[i + 1]))
        {
            return false;
        }
        i++;
    }
    return true;
}

} // namespace nextpilot::plotscope::foundation
