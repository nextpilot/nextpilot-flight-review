#pragma once

// 对位 VSCode `src/vs/base/common/numbers.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`clamp`（numbers.ts:8）、`formatTokenCount`（numbers.ts:15）、`rot`（numbers.ts:28）、
// `Counter`（numbers.ts:32）、`MovingAverage`（numbers.ts:40）、`SlidingWindowAverage`（numbers.ts:56）、
// `isPointWithinTriangle`（numbers.ts:92）、`randomChance`（numbers.ts:118）。
//
// 承载差异（如实标注）：
//   - 基准 `count.toString()` 走 JS 的十进制最短表示；C++ 侧用 `QString::number`，在整数入参下
//     输出一致，非整数尾数格式不保证逐字符相同。
//   - 基准 `Math.random()` 用 `QRandomGenerator::global()->generateDouble()` 承载（同为 [0, 1)）。

#include "base/common/assert.h"

#include <QRandomGenerator>
#include <QString>

#include <cmath>
#include <vector>

namespace nextpilot::plotscope::base {

// numbers.ts:8 `export function clamp(value: number, min: number, max: number): number`
inline double clamp(double value, double min, double max) { return std::fmin(std::fmax(value, min), max); }

// numbers.ts:15 `export function formatTokenCount(count: number): string`
inline QString formatTokenCount(double count)
{
    if (count >= 1'000'000)
    {
        const double value = count / 1'000'000;
        const double floored = std::floor(value * 10) / 10;
        return std::fmod(floored, 1) == 0 ? QString::number(floored, 'f', 0) + QStringLiteral("M")
                                          : QString::number(floored, 'f', 1) + QStringLiteral("M");
    }
    else if (count > 900'000)
    {
        return QStringLiteral("1M");
    }
    else if (count >= 1000)
    {
        return QString::number(std::round(count / 1000), 'f', 0) + QStringLiteral("K");
    }
    return QString::number(count);
}

// numbers.ts:28 `export function rot(index: number, modulo: number): number`
inline int rot(int index, int modulo) { return (modulo + (index % modulo)) % modulo; }

// numbers.ts:32 `export class Counter`
class Counter
{
private:
    int _next = 0;

public:
    int getNext() { return _next++; }
};

// numbers.ts:40 `export class MovingAverage`
class MovingAverage
{
private:
    int _n = 1;
    double _val = 0;

public:
    double update(double value)
    {
        _val = _val + (value - _val) / _n;
        _n += 1;
        return _val;
    }

    // numbers.ts:51 `get value(): number`
    double value() const { return _val; }
};

// numbers.ts:56 `export class SlidingWindowAverage`
class SlidingWindowAverage
{
private:
    int _n = 0;
    double _val = 0;

    std::vector<double> _values;
    int _index = 0;
    double _sum = 0;

public:
    explicit SlidingWindowAverage(int size) : _values(static_cast<size_t>(size), 0.0) {}

    double update(double value)
    {
        const double oldValue = _values[static_cast<size_t>(_index)];
        _values[static_cast<size_t>(_index)] = value;
        _index = (_index + 1) % static_cast<int>(_values.size());

        _sum -= oldValue;
        _sum += value;

        if (_n < static_cast<int>(_values.size()))
        {
            _n += 1;
        }

        _val = _sum / _n;
        return _val;
    }

    // numbers.ts:86 `get value(): number`
    double value() const { return _val; }
};

// numbers.ts:92 `export function isPointWithinTriangle(...)`——Returns whether the point is within the triangle formed by the following 6 x/y point pairs
inline bool isPointWithinTriangle(double x, double y, double ax, double ay, double bx, double by, double cx, double cy)
{
    const double v0x = cx - ax;
    const double v0y = cy - ay;
    const double v1x = bx - ax;
    const double v1y = by - ay;
    const double v2x = x - ax;
    const double v2y = y - ay;

    const double dot00 = v0x * v0x + v0y * v0y;
    const double dot01 = v0x * v1x + v0y * v1y;
    const double dot02 = v0x * v2x + v0y * v2y;
    const double dot11 = v1x * v1x + v1y * v1y;
    const double dot12 = v1x * v2x + v1y * v2y;

    const double invDenom = 1 / (dot00 * dot11 - dot01 * dot01);
    const double u = (dot11 * dot02 - dot01 * dot12) * invDenom;
    const double v = (dot00 * dot12 - dot01 * dot02) * invDenom;

    return u >= 0 && v >= 0 && u + v < 1;
}

// numbers.ts:118 `export function randomChance(p: number): boolean`
inline bool randomChance(double p)
{
    (foundation::assert)(p >= 0 && p <= 1, QStringLiteral("p must be between 0 and 1"));
    return QRandomGenerator::global()->generateDouble() < p;
}

} // namespace nextpilot::plotscope::base
