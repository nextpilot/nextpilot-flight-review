// 对位基准 1.148.0 src/vs/base/common/assert.ts（本次承载 E0 组③所需子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/errors.h"

#include <QString>
#include <functional>
#include <vector>

namespace nextpilot::plotscope::foundation {

// 对位基准 assert.ts:44 assert(condition, messageOrError = 'unexpected state')：
// 条件不满足时抛 BugIndicatingError（消息前缀 "Assertion Failed: "）。
// 载体差异：C++ 标准库 assert 是 <cassert> 宏，函数名用括号包裹阻断宏展开；
// TS 的 Error 实参重载不承载（C++ 只收 QString 消息）。
inline void (assert)(bool condition, const QString &messageOrError = QStringLiteral("unexpected state"))
{
    if (!condition)
    {
        throw BugIndicatingError(QStringLiteral("Assertion Failed: %1").arg(messageOrError));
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
