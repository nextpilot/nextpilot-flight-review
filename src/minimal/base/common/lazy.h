#pragma once

// 对位 VSCode `src/vs/base/common/lazy.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`LazyValueState`（lazy.ts:6-10）、`Lazy<T>`（lazy.ts:12-57）。
//
// 承载差异（如实标注）：
//   - 基准 `get hasValue()` / `get value()` / `get rawValue()` 是访问器属性；C++ 无属性，
//     用同名无参方法承载（`hasValue()` / `value()` / `rawValue()`），取值语义与求值时机不变。
//   - 基准 `_error: Error | undefined` 用 C++ `std::exception_ptr` 承载，`value()` 在已记录
//     异常时用 `std::rethrow_exception` 原样重抛，等价基准的 `throw this._error`。
//   - 基准 `_value?: T` 用 `std::optional<T>` 承载（未求出时为空）。

#include <exception>
#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>

namespace nextpilot::plotscope::base {

// lazy.ts:6 `enum LazyValueState`
enum class LazyValueState
{
    Uninitialized,
    Running,
    Completed,
};

// lazy.ts:12 `export class Lazy<T>`
template <typename T> class Lazy
{
private:
    LazyValueState _state = LazyValueState::Uninitialized;
    std::optional<T> _value;
    std::exception_ptr _error;

    const std::function<T()> _executor;

public:
    explicit Lazy(std::function<T()> executor) : _executor(std::move(executor)) {}

    // lazy.ts:25 `get hasValue(): boolean`
    bool hasValue() const { return _state == LazyValueState::Completed; }

    // lazy.ts:33 `get value(): T`
    T value()
    {
        if (_state == LazyValueState::Uninitialized)
        {
            _state = LazyValueState::Running;
            try
            {
                _value = _executor();
            }
            catch (...)
            {
                _error = std::current_exception();
            }
            _state = LazyValueState::Completed;
        }
        else if (_state == LazyValueState::Running)
        {
            throw std::runtime_error("Cannot read the value of a lazy that is being initialized");
        }

        if (_error)
        {
            std::rethrow_exception(_error);
        }
        return *_value;
    }

    // lazy.ts:56 `get rawValue(): T | undefined`
    std::optional<T> rawValue() const { return _value; }
};

} // namespace nextpilot::plotscope::base
