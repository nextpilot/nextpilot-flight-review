// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewModelEventDispatcher.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewModelEventDispatcher {

// 对位 viewModelEventDispatcher.ts :195 const enum OutgoingViewModelEventKind
enum class OutgoingViewModelEventKind
{
    ContentSizeChanged = 0,
    FocusChanged = 1,
    WidgetFocusChanged = 2,
    ScrollChanged = 3,
    ViewZonesChanged = 4,
    HiddenAreasChanged = 5,
    ReadOnlyEditAttempt = 6,
    CursorStateChanged = 7,
    ModelDecorationsChanged = 8,
    ModelLanguageChanged = 9,
    ModelLanguageConfigurationChanged = 10,
    ModelContentChanged = 11,
    ModelOptionsChanged = 12,
    ModelTokensChanged = 13,
    ModelLineHeightChanged = 14,
    ModelFontChangedEvent = 15,
};

class ViewModelEventDispatcher;
class ViewModelEventsCollector;
class ContentSizeChangedEvent;
class FocusChangedEvent;
class WidgetFocusChangedEvent;
class ScrollChangedEvent;
class ViewZonesChangedEvent;
class HiddenAreasChangedEvent;
class CursorStateChangedEvent;
class ReadOnlyEditAttemptEvent;
class ModelDecorationsChangedEvent;
class ModelLanguageChangedEvent;
class ModelLanguageConfigurationChangedEvent;
class ModelContentChangedEvent;
class ModelOptionsChangedEvent;
class ModelTokensChangedEvent;
class ModelLineHeightChangedEvent;
class ModelFontChangedEvent;

// 对位 viewModelEventDispatcher.ts :15 class ViewModelEventDispatcher
class ViewModelEventDispatcher
{
public:
    std::vector<std::any> eventHandlers;
    std::any viewEventQueue;
    bool isConsumingViewEventQueue;
    std::any collector;
    double collectorCnt;
    std::vector<std::any> outgoingEvents;
    std::vector<std::any> viewEvents;
    double oldContentWidth;
    double oldContentHeight;
    double contentWidth;
    double contentHeight;
    bool contentWidthChanged;
    bool contentHeightChanged;
    bool oldHasFocus;
    bool hasFocus;
    double oldScrollWidth;
    double oldScrollLeft;
    double oldScrollHeight;
    double oldScrollTop;
    double scrollWidth;
    double scrollLeft;
    double scrollHeight;
    double scrollTop;
    bool scrollWidthChanged;
    bool scrollLeftChanged;
    bool scrollHeightChanged;
    bool scrollTopChanged;
    std::any oldSelections;
    std::vector<std::any> selections;
    double oldModelVersionId;
    double modelVersionId;
    QString source;
    std::any reason;
    bool reachedMaxCursorCount;
    std::any event;
};

// 对位 viewModelEventDispatcher.ts :157 class ViewModelEventsCollector
class ViewModelEventsCollector
{
public:
    std::vector<std::any> viewEvents;
    std::vector<std::any> outgoingEvents;
};

// 对位 viewModelEventDispatcher.ts :176 type OutgoingViewModelEvent
using OutgoingViewModelEvent = std::any;

// 对位 viewModelEventDispatcher.ts :214 class ContentSizeChangedEvent
class ContentSizeChangedEvent
{
public:
    double oldContentWidth;
    double oldContentHeight;
    double contentWidth;
    double contentHeight;
    bool contentWidthChanged;
    bool contentHeightChanged;
};

// 对位 viewModelEventDispatcher.ts :247 class FocusChangedEvent
class FocusChangedEvent
{
public:
    bool oldHasFocus;
    bool hasFocus;
};

// 对位 viewModelEventDispatcher.ts :271 class WidgetFocusChangedEvent
class WidgetFocusChangedEvent
{
public:
    bool oldHasFocus;
    bool hasFocus;
};

// 对位 viewModelEventDispatcher.ts :295 class ScrollChangedEvent
class ScrollChangedEvent
{
public:
    double oldScrollWidth;
    double oldScrollLeft;
    double oldScrollHeight;
    double oldScrollTop;
    double scrollWidth;
    double scrollLeft;
    double scrollHeight;
    double scrollTop;
    bool scrollWidthChanged;
    bool scrollLeftChanged;
    bool scrollHeightChanged;
    bool scrollTopChanged;
};

// 对位 viewModelEventDispatcher.ts :349 class ViewZonesChangedEvent
class ViewZonesChangedEvent
{
public:
    // 行为由对位基准承载
};

// 对位 viewModelEventDispatcher.ts :368 class HiddenAreasChangedEvent
class HiddenAreasChangedEvent
{
public:
    // 行为由对位基准承载
};

// 对位 viewModelEventDispatcher.ts :387 class CursorStateChangedEvent
class CursorStateChangedEvent
{
public:
    std::any oldSelections;
    std::vector<std::any> selections;
    double oldModelVersionId;
    double modelVersionId;
    QString source;
    std::any reason;
    bool reachedMaxCursorCount;
};

// 对位 viewModelEventDispatcher.ts :446 class ReadOnlyEditAttemptEvent
class ReadOnlyEditAttemptEvent
{
public:
    // 行为由对位基准承载
};

// 对位 viewModelEventDispatcher.ts :465 class ModelDecorationsChangedEvent
class ModelDecorationsChangedEvent
{
public:
    std::any event;
};

// 对位 viewModelEventDispatcher.ts :481 class ModelLanguageChangedEvent
class ModelLanguageChangedEvent
{
public:
    std::any event;
};

// 对位 viewModelEventDispatcher.ts :497 class ModelLanguageConfigurationChangedEvent
class ModelLanguageConfigurationChangedEvent
{
public:
    std::any event;
};

// 对位 viewModelEventDispatcher.ts :513 class ModelContentChangedEvent
class ModelContentChangedEvent
{
public:
    std::any event;
};

// 对位 viewModelEventDispatcher.ts :529 class ModelOptionsChangedEvent
class ModelOptionsChangedEvent
{
public:
    std::any event;
};

// 对位 viewModelEventDispatcher.ts :545 class ModelTokensChangedEvent
class ModelTokensChangedEvent
{
public:
    std::any event;
};

// 对位 viewModelEventDispatcher.ts :561 class ModelLineHeightChangedEvent
class ModelLineHeightChangedEvent
{
public:
    std::any event;
};

// 对位 viewModelEventDispatcher.ts :577 class ModelFontChangedEvent
class ModelFontChangedEvent
{
public:
    std::any event;
};

} // namespace nextpilot::plotscope::editor::viewModelEventDispatcher
