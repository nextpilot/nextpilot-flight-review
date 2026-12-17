// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/view.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::view {

struct IContentWidgetData;
struct IOverlayWidgetData;
struct IGlyphMarginWidgetData;
class View;
struct ICoordinatedRendering;
class EditorRenderingCoordinator;
class CodeEditorWidgetFocusTracker;

// 对位 view.ts :72 interface IContentWidgetData
struct IContentWidgetData
{
    std::any widget;
    std::any position;
};

// 对位 view.ts :77 interface IOverlayWidgetData
struct IOverlayWidgetData
{
    std::any widget;
    std::any position;
};

// 对位 view.ts :82 interface IGlyphMarginWidgetData
struct IGlyphMarginWidgetData
{
    std::any widget;
    std::any position;
};

// 对位 view.ts :87 class View
class View
{
public:
    std::any widgetFocusTracker;
    std::any scrollbar;
    std::any context;
    std::optional<std::any> viewGpuContext;
    std::vector<std::any> selections;
    std::any viewLines;
    std::optional<std::any> viewLinesGpu;
    std::any viewZones;
    std::any contentWidgets;
    std::any overlayWidgets;
    std::any glyphMarginWidgets;
    std::any viewCursors;
    std::vector<std::any> viewParts;
    std::any viewController;
    bool editContextEnabled;
    std::any accessibilitySupport;
    std::any editContext;
    std::any pointerHandler;
    std::any onWillCopy;
    std::any onWillCut;
    std::any onWillPaste;
    std::any linesContent;
    std::any domNode;
    std::any overflowGuardContainer;
    std::any shouldRecomputeGlyphMarginLanes;
    std::any renderAnimationFrame;
    QString ownerID;
    std::any editorContainer;
    std::any commandDelegate;
    std::any configuration;
    std::any colorTheme;
    std::any model;
    std::any userInputEvents;
    std::any overflowWidgetsDomNode;
    std::any viewDomNode;
    std::any linesContentDomNode;
    std::any viewLinesDomNode;
    std::function<void()> focusTextArea;
    std::function<void()> dispatchTextAreaEvent;
    std::function<void()> getLastRenderData;
    std::function<void()> renderNow;
    std::function<void()> shouldSuppressMouseDownOnViewZone;
    std::function<void()> shouldSuppressMouseDownOnWidget;
    std::function<void()> getPositionFromDOMInfo;
    std::function<void()> visibleRangeForPosition;
    std::function<void()> getLineWidth;
    std::function<void()> linesVisibleRangesForRange;
    std::any window;
    std::function<void()> prepareRenderText;
    std::function<void()> renderText;
    std::function<void()> prepareRender;
    std::function<void()> render;
    std::any scrollTop;
    std::any scrollLeft;
    std::any lineNumber;
    std::any column;
    std::vector<std::any> coordinatedRenderings;
    std::function<void()> dispose;
    bool hasDomElementFocus;
    std::any domFocusTracker;
    std::any onChange;
    bool overflowWidgetsDomNodeHasFocus;
    std::any hadFocus;
};

// 对位 view.ts :844 interface ICoordinatedRendering
struct ICoordinatedRendering
{
    std::any window;
};

// 对位 view.ts :852 class EditorRenderingCoordinator
class EditorRenderingCoordinator
{
public:
    std::vector<std::any> coordinatedRenderings;
    std::function<void()> dispose;
    bool hasDomElementFocus;
    std::any domFocusTracker;
    std::any overflowWidgetsDomNode;
    std::any onChange;
    bool overflowWidgetsDomNodeHasFocus;
    std::any hadFocus;
};

// 对位 view.ts :936 class CodeEditorWidgetFocusTracker
class CodeEditorWidgetFocusTracker
{
public:
    bool hasDomElementFocus;
    std::any domFocusTracker;
    std::any overflowWidgetsDomNode;
    std::any onChange;
    bool overflowWidgetsDomNodeHasFocus;
    std::any hadFocus;
};

} // namespace nextpilot::plotscope::editor::view
