#pragma once

// 对位 VSCode `src/vs/base/common/ime.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`IMEImpl`（ime.ts:8-34）与 `IME` 单例（ime.ts:36）。
//
// 承载差异（如实标注）：基准 `get enabled()` 是访问器属性，`onDidChange` 是字段式
// `Event<void>`；C++ 分别用同名无参方法与 `event()` 访问器承载，取值与订阅语义不变。

#include "base/common/event.h"

namespace nextpilot::plotscope::base {

// ime.ts:8 `export class IMEImpl`
class IMEImpl
{
private:
    foundation::Emitter<void> _onDidChange;

    bool _enabled = true;

public:
    // ime.ts:11 `public readonly onDidChange = this._onDidChange.event`
    foundation::Event<void> onDidChange() const { return _onDidChange.event(); }

    // ime.ts:15 `public get enabled()`
    bool enabled() const { return _enabled; }

    // ime.ts:22 `public enable(): void`——Enable IME
    void enable()
    {
        _enabled = true;
        _onDidChange.fire();
    }

    // ime.ts:30 `public disable(): void`——Disable IME
    void disable()
    {
        _enabled = false;
        _onDidChange.fire();
    }
};

// ime.ts:36 `export const IME = new IMEImpl()`
inline IMEImpl IME;

} // namespace nextpilot::plotscope::base
