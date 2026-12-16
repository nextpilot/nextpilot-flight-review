#pragma once

// 对位 VSCode `src/vs/base/common/functional.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`createSingleCallFunction`（functional.ts:9-32）。
//
// 承载差异（如实标注）：
//   - 基准签名是 `createSingleCallFunction<T extends Function>(this: unknown, fn: T, fnDidRunCallback?): T`，
//     返回与入参同型的闭包，靠 JS `arguments` 转发任意实参、靠闭包变量保存首次结果。
//   - C++ 的 lambda 类型每次由捕获推导，无法「返回入参同型」，故返回 `std::function<void()>`
//     并要求入参同为 `std::function<void()>`；签名从「任意实参、任意返回」收窄为「无参无返回」。
//   - 「只调用一次」的状态用 `std::shared_ptr<bool>` 承载，与基准闭包捕获同义；`result` 因返回
//     类型收窄为 void 而不保存（基准在二次调用时返回首次结果，本承载在无返回值下无对象可返）。

#include <functional>
#include <memory>

namespace nextpilot::plotscope::base {

// functional.ts:9 `export function createSingleCallFunction<T extends Function>(this: unknown, fn: T, fnDidRunCallback?: () => void): T`
inline std::function<void()> createSingleCallFunction(std::function<void()> fn,
                                                      std::function<void()> fnDidRunCallback = {})
{
    auto didCall = std::make_shared<bool>(false);

    return [didCall, fn = std::move(fn), fnDidRunCallback = std::move(fnDidRunCallback)]() {
        if (*didCall)
        {
            return;
        }

        *didCall = true;
        if (fnDidRunCallback)
        {
            try
            {
                fn();
            }
            catch (...)
            {
                fnDidRunCallback();
                throw;
            }
            fnDidRunCallback();
            return;
        }

        fn();
    };
}

} // namespace nextpilot::plotscope::base
