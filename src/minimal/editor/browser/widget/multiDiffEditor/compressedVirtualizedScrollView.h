// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/multiDiffEditor/compressedVirtualizedScrollView.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_multiDiffEditor_compressedVirtualizedScrollView {

struct ICompressedVirtualizedScrollItem;
struct ICompressedVirtualizedScrollViewContext;
struct ICompressedVirtualizedScrollItemContext;
struct ICompressedVirtualizedGeometryEdit;
template <typename TItem> class CompressedVirtualizedScrollView;

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollView.ts :21 interface ICompressedVirtualizedScrollItem
struct ICompressedVirtualizedScrollItem
{
    std::any size;
    std::any maxScroll;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollView.ts :28 interface ICompressedVirtualizedScrollViewContext
struct ICompressedVirtualizedScrollViewContext
{
    std::any contentDomNode;
    std::any overflowWidgetsDomNode;
    std::any scrollLeft;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollView.ts :34 interface ICompressedVirtualizedScrollItemContext
struct ICompressedVirtualizedScrollItemContext
{
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollView.ts :38 interface ICompressedVirtualizedGeometryEdit
struct ICompressedVirtualizedGeometryEdit
{
    std::any fromRevision;
    std::any toRevision;
    std::vector<std::any> edits;
    QString anchorKind;
    double anchorOffset;
    double mappedAnchorOffset;
    double anchorViewportOffset;
    double desiredScrollTop;
    double appliedScrollTop;
    double leadingScrollSlack;
    double trailingScrollSlack;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollView.ts :55 class CompressedVirtualizedScrollView
template <typename TItem> class CompressedVirtualizedScrollView
{
public:
    std::any previousItems;
    std::any previousItemHeights;
    std::any lastScrollDirection;
    std::any pendingAnchor;
    std::any position;
    double viewportOffset;
    std::optional<std::any> item;
    std::optional<std::function<void()>> getItemOffset;
    std::any domNode;
    std::any scrollTop;
    std::any scrollLeft;
    std::any layout;
    std::any scrollDimensions;
    std::any lastGeometryEdit;
    std::any elementToObserve;
    std::any dimension;
    std::any itemGap;
    std::function<void()> createItems;
    std::any style;
    std::any overflow;
    std::any forceIntegerValues;
    std::any scheduleAtNextAnimationFrame;
    std::any smoothScrollDuration;
    std::any vertical;
    std::any horizontal;
    std::any useShadows;
    std::any contentDomNode;
    std::any overflowWidgetsDomNode;
    std::any revision;
    std::any viewportHeight;
    std::any itemHeights;
    std::any reuseAnimation;
    std::any offset;
    std::any items;
    std::any width;
    std::any height;
    std::any scrollWidth;
    std::any requestedScrollTop;
    std::any tx;
    std::any edits;
    std::any mappedAnchorOffset;
    std::any desiredScrollTop;
    std::any appliedScrollTop;
    std::any leadingScrollSlack;
    std::any trailingScrollSlack;
    std::function<void()> runWithScrollAnchor;
};

} // namespace nextpilot::plotscope::editor::widget_multiDiffEditor_compressedVirtualizedScrollView
