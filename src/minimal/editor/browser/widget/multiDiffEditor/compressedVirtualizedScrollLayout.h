// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_multiDiffEditor_compressedVirtualizedScrollLayout {

struct ICompressedVirtualizedItemLayout;
struct ICompressedVirtualizedScrollLayout;
struct ICompressedVirtualizedScrollLayoutInput;
struct ILogicalPosition;
struct ISizeEdit;
struct IAnchoredSizeEditBatch;

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :9 type CompressedVirtualizedItemVisibility
using CompressedVirtualizedItemVisibility = QString;

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :11 interface ICompressedVirtualizedItemLayout
struct ICompressedVirtualizedItemLayout
{
    std::any contentRange;
    std::any renderedRange;
    double maxScrollOffset;
    double scrollOffset;
    std::any visibility;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :28 interface ICompressedVirtualizedScrollLayout
struct ICompressedVirtualizedScrollLayout
{
    std::any revision;
    double scrollTop;
    double logicalScrollHeight;
    double scrollHeight;
    double leadingScrollSlack;
    double trailingScrollSlack;
    double renderedHeight;
    std::any contentViewport;
    std::any renderedViewport;
    double hiddenContentHeightAboveViewport;
    std::vector<std::any> items;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :47 interface ICompressedVirtualizedScrollLayoutInput
struct ICompressedVirtualizedScrollLayoutInput
{
    std::optional<std::any> revision;
    double scrollTop;
    double viewportHeight;
    double itemGap;
    std::vector<double> itemHeights;
    std::optional<double> leadingScrollSlack;
    std::optional<double> trailingScrollSlack;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :57 type LayoutRevision
using LayoutRevision = std::any;

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :59 interface ILogicalPosition
struct ILogicalPosition
{
    std::any revision;
    double offset;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :64 interface ISizeEdit
struct ISizeEdit
{
    std::any oldRange;
    std::any newRange;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :69 interface IAnchoredSizeEditBatch
struct IAnchoredSizeEditBatch
{
    std::any fromRevision;
    std::any toRevision;
    std::vector<std::any> edits;
    std::any anchor;
};

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :76 function asLayoutRevision
inline std::any asLayoutRevision() { return {}; }

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :83 function computeCompressedVirtualizedScrollLayout
inline std::any computeCompressedVirtualizedScrollLayout() { return {}; }

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :154 function computeItemRanges
inline std::any computeItemRanges() { return {}; }

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :167 function createAnchoredSizeEditBatch
inline std::any createAnchoredSizeEditBatch() { return {}; }

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :200 type RemovedPositionAffinity
using RemovedPositionAffinity = QString;

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :202 function mapLogicalPosition
inline std::any mapLogicalPosition() { return {}; }

// 对位 widget/multiDiffEditor/compressedVirtualizedScrollLayout.ts :223 function computeCompressedVirtualizedScrollHeight
inline std::any computeCompressedVirtualizedScrollHeight() { return {}; }

} // namespace nextpilot::plotscope::editor::widget_multiDiffEditor_compressedVirtualizedScrollLayout
