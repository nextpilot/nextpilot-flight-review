// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/utils.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_utils {

class ObservableElementSizeObserver;
class ViewZoneOverlayWidget;
struct IObservableViewZone;
class PlaceholderViewZone;
class ManagedOverlayWidget;
struct CSSStyle;
class DisposableCancellationTokenSource;
struct IRefCounted;
template <typename T> class RefCounted;
template <typename T> class BaseRefCounted;
template <typename T> class ClonedRefCounted;

// 对位 widget/diffEditor/utils.ts :19 function joinCombine
inline std::any joinCombine() { return {}; }

// 对位 widget/diffEditor/utils.ts :60 function applyObservableDecorations
inline std::any applyObservableDecorations() { return {}; }

// 对位 widget/diffEditor/utils.ts :75 function appendRemoveOnDispose
inline std::any appendRemoveOnDispose() { return {}; }

// 对位 widget/diffEditor/utils.ts :82 function prependRemoveOnDispose
inline std::any prependRemoveOnDispose() { return {}; }

// 对位 widget/diffEditor/utils.ts :89 class ObservableElementSizeObserver
class ObservableElementSizeObserver
{
public:
    std::any elementSizeObserver;
    std::any width;
    std::any height;
    std::any automaticLayout;
};

// 对位 widget/diffEditor/utils.ts :129 function animatedObservable
inline std::any animatedObservable() { return {}; }

// 对位 widget/diffEditor/utils.ts :188 function deepMerge
inline std::any deepMerge() { return {}; }

// 对位 widget/diffEditor/utils.ts :207 class ViewZoneOverlayWidget
class ViewZoneOverlayWidget
{
public:
    std::any editor;
    std::any viewZone;
    std::any htmlElement;
    std::any height;
    std::any top;
};

// 对位 widget/diffEditor/utils.ts :223 interface IObservableViewZone
struct IObservableViewZone
{
    std::optional<std::any> onChange;
    std::any actualTop;
    std::any actualHeight;
    std::any afterLineNumber;
    std::any heightInPx;
    std::any overlayWidget;
    std::function<void()> getId;
    std::function<void()> getDomNode;
    std::function<void()> getPosition;
    std::any editor;
    std::any domElement;
    std::any height;
    std::any width;
    std::any top;
    QString visibility;
    QString display;
    std::any paddingLeft;
    std::any paddingRight;
    std::any changeTracker;
    std::vector<std::any> owners;
    std::any disposable;
    std::any debugOwner;
    std::any base;
};

// 对位 widget/diffEditor/utils.ts :231 class PlaceholderViewZone
class PlaceholderViewZone
{
public:
    std::any actualTop;
    std::any actualHeight;
    std::optional<std::any> onChange;
    std::any afterLineNumber;
    std::any heightInPx;
};

// 对位 widget/diffEditor/utils.ts :271 class ManagedOverlayWidget
class ManagedOverlayWidget
{
public:
    std::any overlayWidget;
    std::function<void()> getId;
    std::function<void()> getDomNode;
    std::function<void()> getPosition;
    std::any editor;
    std::any domElement;
};

// 对位 widget/diffEditor/utils.ts :293 interface CSSStyle
struct CSSStyle
{
    std::any height;
    std::any width;
    std::any top;
    QString visibility;
    QString display;
    std::any paddingLeft;
    std::any paddingRight;
};

// 对位 widget/diffEditor/utils.ts :303 function applyStyle
inline std::any applyStyle() { return {}; }

// 对位 widget/diffEditor/utils.ts :321 function applyViewZones
inline std::any applyViewZones() { return {}; }

// 对位 widget/diffEditor/utils.ts :388 class DisposableCancellationTokenSource
class DisposableCancellationTokenSource
{
public:
    // 行为由对位基准承载
};

// 对位 widget/diffEditor/utils.ts :394 function translatePosition
inline std::any translatePosition() { return {}; }

// 对位 widget/diffEditor/utils.ts :433 function filterWithPrevious
inline std::any filterWithPrevious() { return {}; }

// 对位 widget/diffEditor/utils.ts :442 interface IRefCounted
struct IRefCounted
{
};

// 对位 widget/diffEditor/utils.ts :446 class RefCounted
template <typename T> class RefCounted
{
public:
    // 行为由对位基准承载
};

// 对位 widget/diffEditor/utils.ts :469 class BaseRefCounted
template <typename T> class BaseRefCounted
{
public:
    std::vector<std::any> owners;
    std::any disposable;
    std::any debugOwner;
};

// 对位 widget/diffEditor/utils.ts :521 class ClonedRefCounted
template <typename T> class ClonedRefCounted
{
public:
    std::any base;
    std::any debugOwner;
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_utils
