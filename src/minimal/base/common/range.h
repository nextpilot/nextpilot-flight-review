#pragma once

// 对位 VSCode `src/vs/base/common/range.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`IRange`（range.ts:6-9）、`IRangedGroup`（range.ts:11-14）、
// `Range` 命名空间（range.ts:16-60：`intersect` / `isEmpty` / `intersects` / `relativeComplement`）。

#include <vector>

namespace nextpilot::plotscope::base {

// range.ts:6 `export interface IRange`
struct IRange
{
    int start;
    int end;
};

// range.ts:11 `export interface IRangedGroup`
struct IRangedGroup
{
    IRange range;
    int size;
};

// range.ts:16 `export namespace Range`
namespace Range {

// range.ts:22 `export function intersect(one: IRange, other: IRange): IRange`
inline IRange intersect(const IRange &one, const IRange &other)
{
    if (one.start >= other.end || other.start >= one.end)
    {
        return IRange{0, 0};
    }

    const int start = one.start > other.start ? one.start : other.start;
    const int end = one.end < other.end ? one.end : other.end;

    if (end - start <= 0)
    {
        return IRange{0, 0};
    }

    return IRange{start, end};
}

// range.ts:37 `export function isEmpty(range: IRange): boolean`
inline bool isEmpty(const IRange &range) { return range.end - range.start <= 0; }

// range.ts:41 `export function intersects(one: IRange, other: IRange): boolean`
inline bool intersects(const IRange &one, const IRange &other) { return !isEmpty(intersect(one, other)); }

// range.ts:45 `export function relativeComplement(one: IRange, other: IRange): IRange[]`
inline std::vector<IRange> relativeComplement(const IRange &one, const IRange &other)
{
    std::vector<IRange> result;
    const IRange first{one.start, other.start < one.end ? other.start : one.end};
    const IRange second{other.end > one.start ? other.end : one.start, one.end};

    if (!isEmpty(first))
    {
        result.push_back(first);
    }

    if (!isEmpty(second))
    {
        result.push_back(second);
    }

    return result;
}

} // namespace Range

} // namespace nextpilot::plotscope::base
