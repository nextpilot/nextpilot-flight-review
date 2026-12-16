#pragma once

// 对位 VSCode `src/vs/base/common/symbols.ts`（VSCode 1.148.0，commit 661626d0）。
// 承载 `MicrotaskDelay`（symbols.ts:9）。
//
// 语言映射：C++ 没有 `Symbol` 原语。`Symbol('MicrotaskDelay')` 的作用是“一个不与其它值相等的唯一标记”，
// 承载为内部链接的哨兵常量（命名空间作用域的 `const` 默认内部链接，逐 TU 一份）：
// 判定“是否为 microtask 延迟”以地址比较（`&delay == &MicrotaskDelay`）承载 Symbol 的同一性语义，
// 同一 TU 内引用到的是同一个实例，与基准一致。

namespace nextpilot::plotscope::base {

// 对位 symbols.ts:9 MicrotaskDelay：可传给 Delayed，表示用 microtask 延迟。
const int MicrotaskDelay = 0;

} // namespace nextpilot::plotscope::base
