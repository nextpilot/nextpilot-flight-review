// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/multiDiffEditor/multiDiffEditorWidgetImpl.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_multiDiffEditor_multiDiffEditorWidgetImpl {

class MultiDiffEditorWidgetImpl;
struct IMultiDiffEditorViewState;
struct IMultiDiffDocState;
struct IMultiDiffEditorLayoutDebugState;
struct IMultiDiffEditorItemLayoutDebugState;
struct ISerializedOffsetRange;
class VirtualizedViewItem;

// 对位 widget/multiDiffEditor/multiDiffEditorWidgetImpl.ts :38 class MultiDiffEditorWidgetImpl
class MultiDiffEditorWidgetImpl
{
public:
    std::any optionsOverride;
    std::any layoutDebugState;
    std::any visibleDiffItems;
    std::any logger;
    std::any element;
    std::any dimension;
    std::any viewModel;
    std::any workbenchUIElementFactory;
    std::any variantConfiguration;
    std::any diffLayoutOptions;
    std::any diffEditorOptions;
    std::any paddingBottomPx;
    std::any size;
    std::any maxScroll;
    std::any getId;
    std::function<void()> getTemplateId;
    std::any getUnboundSize;
    std::function<void()> createTemplate;
    std::any onDidBind;
    std::any file;
    std::any collapsed;
    std::any expectedExpandedContentHeight;
    std::any selections;
    std::function<void()> onWillUnbind;
    std::any contentHeight;
    std::any expandedContentHeight;
    std::any items;
    std::any scrollLeft;
    std::any scrollDimensions;
    std::any layout;
    std::any revision;
    std::any scrollTop;
    std::any logicalScrollHeight;
    std::any scrollHeight;
    std::any renderedHeight;
    std::any leadingScrollSlack;
    std::any trailingScrollSlack;
    std::any contentViewport;
    std::any renderedViewport;
    std::any hiddenContentHeightAboveViewport;
    std::any geometryEdit;
    std::any edits;
    std::any oldRange;
    std::any newRange;
    std::any spaceBetweenPx;
    std::function<void()> getScrollTop;
    std::function<void()> isPreserveFocusOnLoad;
    std::any requested;
    std::any applied;
    std::any landed;
    std::any hadDocStates;
    std::any hadActiveDiffItemKey;
    std::any hadScrollState;
    std::any range;
    std::any scrollState;
    std::any top;
    std::any left;
    std::any docStates;
    std::any activeDiffItemKey;
    std::any activeDiffItem;
    std::any lastDocStates;
    std::any lastActiveDiffItemKey;
    std::any pendingScrollState;
    std::any lastPendingScrollDimensions;
    std::any viewItems;
    std::any key;
    std::any availableKeys;
    double width;
    double height;
    double scrollWidth;
    double fromRevision;
    double toRevision;
    QString anchorKind;
    double anchorOffset;
    double mappedAnchorOffset;
    double anchorViewportOffset;
    double desiredScrollTop;
    double appliedScrollTop;
    QString label;
    std::any originalUri;
    std::any modifiedUri;
    bool hasTemplate;
    std::any verticalState;
    double itemViewportOffset;
    std::any contentRange;
    std::any renderedRange;
    double maxScrollOffset;
    double scrollOffset;
    QString visibility;
    double start;
    double endExclusive;
    std::any managedItem;
};

// 对位 widget/multiDiffEditor/multiDiffEditorWidgetImpl.ts :711 interface IMultiDiffEditorViewState
struct IMultiDiffEditorViewState
{
    std::any scrollState;
    std::optional<std::map<QString, std::any>> docStates;
    std::optional<QString> activeDiffItemKey;
};

// 对位 widget/multiDiffEditor/multiDiffEditorWidgetImpl.ts :718 interface IMultiDiffDocState
struct IMultiDiffDocState
{
    bool collapsed;
    std::optional<std::vector<std::any>> selections;
};

// 对位 widget/multiDiffEditor/multiDiffEditorWidgetImpl.ts :723 interface IMultiDiffEditorLayoutDebugState
struct IMultiDiffEditorLayoutDebugState
{
    double scrollLeft;
    std::any scrollDimensions;
    double width;
    double height;
    double scrollWidth;
    double scrollHeight;
    std::any layout;
    double revision;
    double scrollTop;
    double logicalScrollHeight;
    double renderedHeight;
    double leadingScrollSlack;
    double trailingScrollSlack;
    std::any contentViewport;
    std::any renderedViewport;
    double hiddenContentHeightAboveViewport;
    std::any geometryEdit;
    double fromRevision;
    double toRevision;
    std::any edits;
    std::any oldRange;
    std::any newRange;
    QString anchorKind;
    double anchorOffset;
    double mappedAnchorOffset;
    double anchorViewportOffset;
    double desiredScrollTop;
    double appliedScrollTop;
    std::vector<std::any> items;
};

// 对位 widget/multiDiffEditor/multiDiffEditorWidgetImpl.ts :762 interface IMultiDiffEditorItemLayoutDebugState
struct IMultiDiffEditorItemLayoutDebugState
{
    QString key;
    QString label;
    std::any originalUri;
    std::any modifiedUri;
    bool collapsed;
    bool hasTemplate;
    std::any verticalState;
    double contentHeight;
    double itemViewportOffset;
    double maxScroll;
    std::any layout;
    std::any contentRange;
    std::any renderedRange;
    double maxScrollOffset;
    double scrollOffset;
    QString visibility;
};

// 对位 widget/multiDiffEditor/multiDiffEditorWidgetImpl.ts :783 interface ISerializedOffsetRange
struct ISerializedOffsetRange
{
    double start;
    double endExclusive;
};

// 对位 widget/multiDiffEditor/multiDiffEditorWidgetImpl.ts :792 class VirtualizedViewItem
class VirtualizedViewItem
{
public:
    std::any key;
    std::any label;
    std::any originalUri;
    std::any modifiedUri;
    std::any collapsed;
    std::any hasTemplate;
    std::any verticalState;
    std::any contentHeight;
    std::any itemViewportOffset;
    std::any maxScroll;
    std::any layout;
    std::any contentRange;
    std::any renderedRange;
    std::any maxScrollOffset;
    std::any scrollOffset;
    std::any visibility;
    std::any managedItem;
    std::any scrollLeft;
    std::any logger;
    std::any selections;
    std::any expandedContentHeight;
};

} // namespace nextpilot::plotscope::editor::widget_multiDiffEditor_multiDiffEditorWidgetImpl
