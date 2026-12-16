#pragma once

// 对位 VSCode `src/vs/base/common/layout.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `IAnchor`（layout.ts:10）、`AnchorAlignment`（:16）、`AnchorPosition`（:20）、
// `AnchorAxisAlignment`（:24）、`IPosition`（:28）、`ISize`（:33）、`IRect`（:38）、
// `LayoutAnchorPosition`（:40）、`LayoutAnchorMode`（:45）、`ILayoutAnchor`（:50）、
// `ILayoutResult`（:57）、`layout`（:65）、`ILayout2DOptions`（:91）、`ILayout2DResult`（:97）、
// `layout2d`（:104）。
//
// 语言映射：
//   - 基准 `interface IPosition` / `ISize` / `IRect` 是结构化类型，此处用聚合 struct 承载，
//     字段名与顺序一一对应；`IRect extends IPosition, ISize` 用公有继承表达。
//   - 基准 `ILayoutResult.result` 的值域是字面量联合 `'ok' | 'flipped' | 'overlap'`，C++ 无
//     字面量类型，此处用 `QString` 存放同一组字符串值，比较点与基准逐一对应。
//   - 基准 `options?: ILayout2DOptions` 的可选参数用指针承载（`nullptr` 即未传）。
//   - 基准的 `const enum` 在此统一落成 `enum class`（取值与基准一致）。
//   - 基准坐标与尺寸都是 `number`；本仓像素坐标统一用 `int`，以便与 `IRange`（range.h）的
//     整数域直接相交判断。随之 `layoutBeforeAnchorBoundary < viewSize / 2` 是整数除法，
//     取值仍与基准的浮点比较在像素整数输入下同解。

#include "base/common/range.h"

#include <QString>

#include <optional>

namespace nextpilot::plotscope::base {

struct IAnchor
{
    int x;
    int y;
    std::optional<int> width;
    std::optional<int> height;
};

enum class AnchorAlignment
{
    LEFT,
    RIGHT
};

enum class AnchorPosition
{
    BELOW,
    ABOVE
};

enum class AnchorAxisAlignment
{
    VERTICAL,
    HORIZONTAL
};

struct IPosition
{
    int top;
    int left;
};

struct ISize
{
    int width;
    int height;
};

struct IRect : IPosition, ISize
{
};

enum class LayoutAnchorPosition
{
    Before,
    After
};

enum class LayoutAnchorMode
{
    AVOID,
    ALIGN
};

struct ILayoutAnchor
{
    int offset;
    int size;
    std::optional<LayoutAnchorMode> mode; // default: AVOID
    LayoutAnchorPosition position;
};

struct ILayoutResult
{
    int position;
    QString result;
};

/**
 * Lays out a one dimensional view next to an anchor in a viewport.
 *
 * @returns The view offset within the viewport.
 */
inline ILayoutResult layout(int viewportSize, int viewSize, const ILayoutAnchor &anchor)
{
    const int layoutAfterAnchorBoundary =
        anchor.mode == LayoutAnchorMode::ALIGN ? anchor.offset : anchor.offset + anchor.size;
    const int layoutBeforeAnchorBoundary =
        anchor.mode == LayoutAnchorMode::ALIGN ? anchor.offset + anchor.size : anchor.offset;

    if (anchor.position == LayoutAnchorPosition::Before)
    {
        if (viewSize <= viewportSize - layoutAfterAnchorBoundary)
        {
            return {layoutAfterAnchorBoundary, QStringLiteral("ok")}; // happy case, lay it out after the anchor
        }

        if (viewSize <= layoutBeforeAnchorBoundary)
        {
            return {layoutBeforeAnchorBoundary - viewSize, QStringLiteral("flipped")}; // ok case, lay it out before
                                                                                       // the anchor
        }

        return {std::max(viewportSize - viewSize, 0), QStringLiteral("overlap")}; // sad case, lay it over the anchor
    }
    else
    {
        if (viewSize <= layoutBeforeAnchorBoundary)
        {
            return {layoutBeforeAnchorBoundary - viewSize, QStringLiteral("ok")}; // happy case, lay it out before
                                                                                  // the anchor
        }

        if (viewSize <= viewportSize - layoutAfterAnchorBoundary && layoutBeforeAnchorBoundary < viewSize / 2)
        {
            return {layoutAfterAnchorBoundary, QStringLiteral("flipped")}; // ok case, lay it out after the anchor
        }

        return {0, QStringLiteral("overlap")}; // sad case, lay it over the anchor
    }
}

struct ILayout2DOptions
{
    std::optional<AnchorAlignment> anchorAlignment;         // default: left
    std::optional<AnchorPosition> anchorPosition;           // default: above
    std::optional<AnchorAxisAlignment> anchorAxisAlignment; // default: vertical
};

struct ILayout2DResult
{
    int top;
    int left;
    int bottom;
    int right;
    AnchorAlignment anchorAlignment;
    AnchorPosition anchorPosition;
};

inline ILayout2DResult layout2d(const IRect &viewport, const ISize &view, const IRect &anchor,
                                const ILayout2DOptions *options = nullptr)
{
    AnchorAlignment anchorAlignment =
        (options && options->anchorAlignment) ? *options->anchorAlignment : AnchorAlignment::LEFT;
    AnchorPosition anchorPosition =
        (options && options->anchorPosition) ? *options->anchorPosition : AnchorPosition::BELOW;
    const AnchorAxisAlignment anchorAxisAlignment =
        (options && options->anchorAxisAlignment) ? *options->anchorAxisAlignment : AnchorAxisAlignment::VERTICAL;

    int top;
    int left;

    if (anchorAxisAlignment == AnchorAxisAlignment::VERTICAL)
    {
        const ILayoutAnchor verticalAnchor{anchor.top - viewport.top, anchor.height, std::nullopt,
                                           anchorPosition == AnchorPosition::BELOW ? LayoutAnchorPosition::Before
                                                                                   : LayoutAnchorPosition::After};
        ILayoutAnchor horizontalAnchor{anchor.left, anchor.width, LayoutAnchorMode::ALIGN,
                                       anchorAlignment == AnchorAlignment::LEFT ? LayoutAnchorPosition::Before
                                                                                : LayoutAnchorPosition::After};

        const ILayoutResult verticalLayoutResult = layout(viewport.height, view.height, verticalAnchor);
        top = verticalLayoutResult.position + viewport.top;

        if (verticalLayoutResult.result == QStringLiteral("flipped"))
        {
            anchorPosition = anchorPosition == AnchorPosition::BELOW ? AnchorPosition::ABOVE : AnchorPosition::BELOW;
        }

        // if view intersects vertically with anchor, we must avoid the anchor
        if (Range::intersects({top, top + view.height},
                              {verticalAnchor.offset, verticalAnchor.offset + verticalAnchor.size}))
        {
            horizontalAnchor.mode = LayoutAnchorMode::AVOID;
        }

        const ILayoutResult horizontalLayoutResult = layout(viewport.width, view.width, horizontalAnchor);
        left = horizontalLayoutResult.position;

        if (horizontalLayoutResult.result == QStringLiteral("flipped"))
        {
            anchorAlignment = anchorAlignment == AnchorAlignment::LEFT ? AnchorAlignment::RIGHT : AnchorAlignment::LEFT;
        }
    }
    else
    {
        ILayoutAnchor horizontalAnchor{anchor.left, anchor.width, std::nullopt,
                                       anchorAlignment == AnchorAlignment::LEFT ? LayoutAnchorPosition::Before
                                                                                : LayoutAnchorPosition::After};
        ILayoutAnchor verticalAnchor{anchor.top, anchor.height, LayoutAnchorMode::ALIGN,
                                     anchorPosition == AnchorPosition::BELOW ? LayoutAnchorPosition::Before
                                                                             : LayoutAnchorPosition::After};

        const ILayoutResult horizontalLayoutResult = layout(viewport.width, view.width, horizontalAnchor);
        left = horizontalLayoutResult.position;

        if (horizontalLayoutResult.result == QStringLiteral("flipped"))
        {
            anchorAlignment = anchorAlignment == AnchorAlignment::LEFT ? AnchorAlignment::RIGHT : AnchorAlignment::LEFT;
        }

        // if view intersects horizontally with anchor, we must avoid the anchor
        if (Range::intersects({left, left + view.width},
                              {horizontalAnchor.offset, horizontalAnchor.offset + horizontalAnchor.size}))
        {
            verticalAnchor.mode = LayoutAnchorMode::AVOID;
        }

        const ILayoutResult verticalLayoutResult = layout(viewport.height, view.height, verticalAnchor);
        top = verticalLayoutResult.position + viewport.top;

        if (verticalLayoutResult.result == QStringLiteral("flipped"))
        {
            anchorPosition = anchorPosition == AnchorPosition::BELOW ? AnchorPosition::ABOVE : AnchorPosition::BELOW;
        }
    }

    const int right = viewport.width - (left + view.width);
    const int bottom = viewport.height - (top + view.height);

    return {top, left, bottom, right, anchorAlignment, anchorPosition};
}

} // namespace nextpilot::plotscope::base
