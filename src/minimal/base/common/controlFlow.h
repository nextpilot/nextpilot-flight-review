#pragma once

// 对位 VSCode `src/vs/base/common/controlFlow.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`ReentrancyBarrier`（controlFlow.ts:14-69）。
//
// 承载差异（如实标注）：基准 `makeExclusiveOrSkip<TArgs extends unknown[]>(fn)` 返回可变参数闭包，
// C++ 无变参闭包，用 `std::function<void()>` 承载同一「占用期间跳过、否则独占执行」语义；
// 基准 `get isOccupied()` 访问器改同名无参方法。

#include "base/common/errors.h"

#include <functional>

namespace nextpilot::plotscope::base {

// controlFlow.ts:14 `export class ReentrancyBarrier`——Prevents code from being re-entrant.
class ReentrancyBarrier
{
private:
    bool _isOccupied = false;

public:
    // controlFlow.ts:21 `public runExclusivelyOrSkip(runner: () => void): void`
    // Calls `runner` if the barrier is not occupied. During the call, the barrier becomes occupied.
    void runExclusivelyOrSkip(const std::function<void()> &runner)
    {
        if (_isOccupied)
        {
            return;
        }
        _isOccupied = true;
        try
        {
            runner();
        }
        catch (...)
        {
            _isOccupied = false;
            throw;
        }
        _isOccupied = false;
    }

    // controlFlow.ts:37 `public runExclusivelyOrThrow(runner: () => void): void`
    // Calls `runner`. If the barrier is occupied, throws an error. During the call, the barrier becomes active.
    void runExclusivelyOrThrow(const std::function<void()> &runner)
    {
        if (_isOccupied)
        {
            throw foundation::BugIndicatingError(QStringLiteral("ReentrancyBarrier: reentrant call detected!"));
        }
        _isOccupied = true;
        try
        {
            runner();
        }
        catch (...)
        {
            _isOccupied = false;
            throw;
        }
        _isOccupied = false;
    }

    // controlFlow.ts:52 `public get isOccupied()`——Indicates if some runner occupies this barrier.
    bool isOccupied() const { return _isOccupied; }

    // controlFlow.ts:56 `public makeExclusiveOrSkip<TArgs extends unknown[]>(fn): (...args: TArgs) => void`
    std::function<void()> makeExclusiveOrSkip(std::function<void()> fn)
    {
        return [this, fn = std::move(fn)]() {
            if (this->_isOccupied)
            {
                return;
            }
            this->_isOccupied = true;
            try
            {
                fn();
            }
            catch (...)
            {
                this->_isOccupied = false;
                throw;
            }
            this->_isOccupied = false;
        };
    }
};

} // namespace nextpilot::plotscope::base
