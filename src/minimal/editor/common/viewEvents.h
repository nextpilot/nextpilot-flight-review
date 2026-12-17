// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewEvents.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewEvents {

// 对位 viewEvents.ts :15 const enum ViewEventType
enum class ViewEventType
{
    ViewCompositionStart = 0,
    ViewCompositionEnd = 1,
    ViewConfigurationChanged = 2,
    ViewCursorStateChanged = 3,
    ViewDecorationsChanged = 4,
    ViewFlushed = 5,
    ViewFocusChanged = 6,
    ViewLanguageConfigurationChanged = 7,
    ViewLineMappingChanged = 8,
    ViewLinesChanged = 9,
    ViewLinesDeleted = 10,
    ViewLinesInserted = 11,
    ViewRevealRangeRequest = 12,
    ViewScrollChanged = 13,
    ViewThemeChanged = 14,
    ViewTokensChanged = 15,
    ViewTokensColorsChanged = 16,
    ViewZonesChanged = 17,
};

// 对位 viewEvents.ts :184 const enum VerticalRevealType
enum class VerticalRevealType
{
    Simple = 0,
    Center = 1,
    CenterIfOutsideViewport = 2,
    Top = 3,
    Bottom = 4,
    NearTop = 5,
    NearTopIfOutsideViewport = 6,
};

class ViewCompositionStartEvent;
class ViewCompositionEndEvent;
class ViewConfigurationChangedEvent;
class ViewCursorStateChangedEvent;
class ViewDecorationsChangedEvent;
class ViewFlushedEvent;
class ViewFocusChangedEvent;
class ViewLanguageConfigurationEvent;
class ViewLineMappingChangedEvent;
class ViewLinesChangedEvent;
class ViewLinesDeletedEvent;
class ViewLinesInsertedEvent;
class ViewRevealRangeRequestEvent;
class ViewScrollChangedEvent;
class ViewThemeChangedEvent;
class ViewTokensChangedEvent;
class ViewTokensColorsChangedEvent;
class ViewZonesChangedEvent;

// 对位 viewEvents.ts :36 class ViewCompositionStartEvent
class ViewCompositionStartEvent
{
public:
    // 行为由对位基准承载
};

// 对位 viewEvents.ts :41 class ViewCompositionEndEvent
class ViewCompositionEndEvent
{
public:
    // 行为由对位基准承载
};

// 对位 viewEvents.ts :46 class ViewConfigurationChangedEvent
class ViewConfigurationChangedEvent
{
public:
    std::any source;
};

// 对位 viewEvents.ts :61 class ViewCursorStateChangedEvent
class ViewCursorStateChangedEvent
{
public:
    std::any selections;
    std::any modelSelections;
    std::any reason;
};

// 对位 viewEvents.ts :72 class ViewDecorationsChangedEvent
class ViewDecorationsChangedEvent
{
public:
    bool affectsMinimap;
    bool affectsOverviewRuler;
    bool affectsGlyphMargin;
    bool affectsLineNumber;
};

// 对位 viewEvents.ts :96 class ViewFlushedEvent
class ViewFlushedEvent
{
public:
    bool isFocused;
    std::any fromLineNumber;
    std::any count;
    double toLineNumber;
    std::any source;
    std::any minimalReveal;
    std::any range;
    std::any selections;
    std::any verticalType;
    std::any revealHorizontal;
    std::any scrollType;
    double scrollWidth;
    double scrollLeft;
    double scrollHeight;
    double scrollTop;
    bool scrollWidthChanged;
    bool scrollLeftChanged;
    bool scrollHeightChanged;
    bool scrollTopChanged;
    std::any theme;
    std::any ranges;
};

// 对位 viewEvents.ts :105 class ViewFocusChangedEvent
class ViewFocusChangedEvent
{
public:
    bool isFocused;
};

// 对位 viewEvents.ts :116 class ViewLanguageConfigurationEvent
class ViewLanguageConfigurationEvent
{
public:
    // 行为由对位基准承载
};

// 对位 viewEvents.ts :121 class ViewLineMappingChangedEvent
class ViewLineMappingChangedEvent
{
public:
    std::any fromLineNumber;
    std::any count;
    double toLineNumber;
    std::any source;
    std::any minimalReveal;
    std::any range;
    std::any selections;
    std::any verticalType;
    std::any revealHorizontal;
    std::any scrollType;
    double scrollWidth;
    double scrollLeft;
    double scrollHeight;
    double scrollTop;
    bool scrollWidthChanged;
    bool scrollLeftChanged;
    bool scrollHeightChanged;
    bool scrollTopChanged;
    std::any theme;
    std::any ranges;
};

// 对位 viewEvents.ts :130 class ViewLinesChangedEvent
class ViewLinesChangedEvent
{
public:
    std::any fromLineNumber;
    std::any count;
};

// 对位 viewEvents.ts :146 class ViewLinesDeletedEvent
class ViewLinesDeletedEvent
{
public:
    double fromLineNumber;
    double toLineNumber;
};

// 对位 viewEvents.ts :165 class ViewLinesInsertedEvent
class ViewLinesInsertedEvent
{
public:
    double fromLineNumber;
    double toLineNumber;
};

// 对位 viewEvents.ts :194 class ViewRevealRangeRequestEvent
class ViewRevealRangeRequestEvent
{
public:
    std::any source;
    std::any minimalReveal;
    std::any range;
    std::any selections;
    std::any verticalType;
    std::any revealHorizontal;
    std::any scrollType;
};

// 对位 viewEvents.ts :232 class ViewScrollChangedEvent
class ViewScrollChangedEvent
{
public:
    double scrollWidth;
    double scrollLeft;
    double scrollHeight;
    double scrollTop;
    bool scrollWidthChanged;
    bool scrollLeftChanged;
    bool scrollHeightChanged;
    bool scrollTopChanged;
};

// 对位 viewEvents.ts :259 class ViewThemeChangedEvent
class ViewThemeChangedEvent
{
public:
    std::any theme;
};

// 对位 viewEvents.ts :268 class ViewTokensChangedEvent
class ViewTokensChangedEvent
{
public:
    std::any ranges;
    double fromLineNumber;
    double toLineNumber;
};

// 对位 viewEvents.ts :288 class ViewTokensColorsChangedEvent
class ViewTokensColorsChangedEvent
{
public:
    // 行为由对位基准承载
};

// 对位 viewEvents.ts :297 class ViewZonesChangedEvent
class ViewZonesChangedEvent
{
public:
    // 行为由对位基准承载
};

// 对位 viewEvents.ts :306 type ViewEvent
using ViewEvent = std::any;

} // namespace nextpilot::plotscope::editor::viewEvents
