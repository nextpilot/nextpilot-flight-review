// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/ghostText/ghostTextView.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_ghostText_ghostTextView {

struct IGhostTextWidgetData;
class GhostTextWidgetWarning;
class GhostTextView;
class GhostTextAttachedData;
struct WidgetDomElement;
class AdditionalLinesData;
class AdditionalLinesWidget;
class LineData;

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :40 interface IGhostTextWidgetData
struct IGhostTextWidgetData
{
    std::any ghostText;
    std::any warning;
};

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :46 class GhostTextWidgetWarning
class GhostTextWidgetWarning
{
public:
    std::any icon;
};

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :62 class GhostTextView
class GhostTextView
{
public:
    std::vector<QString> extraClasses;
    bool isClickable;
    bool shouldKeepCursorStable;
    std::any minReservedLineCount;
    std::any useSyntaxHighlighting;
    bool highlightShortText;
    std::any editor;
    std::any data;
    std::any options;
    std::optional<bool> highlightShortSuggestions;
    std::any position;
    std::any preference;
    std::any positionAffinity;
    std::any allowEditorOverflow;
    std::any domNode;
    std::any class_;
    std::any style;
    std::any width;
    std::any height;
    std::any marginLeft;
    std::any color;
    std::function<void()> ref;
    std::any display;
    std::any alignContent;
    std::any alignItems;
    std::any inlineTexts;
    std::any additionalLines;
    std::any lineNumber;
    std::any additionalReservedLineCount;
    std::any targetTextModel;
    std::any handleInlineCompletionShown;
    std::any range;
    std::any description;
    std::any after;
    std::any content;
    std::any tokens;
    std::any inlineClassName;
    std::any cursorStops;
    std::any attachedData;
    std::any showIfCollapsed;
    std::optional<std::any> ghostTextViewWarningWidgetData;
    std::any decorations;
    std::any viewZoneInfo;
    std::any lines;
    std::any afterLineNumber;
    std::any heightInLines;
    std::any afterColumnAffinity;
    std::function<void()> onComputedHeight;
};

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :364 class GhostTextAttachedData
class GhostTextAttachedData
{
public:
    // 行为由对位基准承载
};

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :368 interface WidgetDomElement
struct WidgetDomElement
{
    std::optional<std::any> ghostTextViewWarningWidgetData;
    std::any range;
};

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :443 class AdditionalLinesData
class AdditionalLinesData
{
public:
    std::any lineNumber;
    std::any additionalLines;
    std::any minReservedLineCount;
};

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :461 class AdditionalLinesWidget
class AdditionalLinesWidget
{
public:
    std::any viewZoneInfo;
    std::any editor;
    std::any lines;
    std::any shouldKeepCursorStable;
    std::any isClickable;
    std::any afterLineNumber;
    std::any heightInLines;
    std::any afterColumnAffinity;
    std::function<void()> onComputedHeight;
    std::any content;
    std::vector<std::any> decorations;
};

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :621 class LineData
class LineData
{
public:
    std::any content;
    std::vector<std::any> decorations;
};

// 对位 inlineCompletions/browser/view/ghostText/ghostTextView.ts :702 const ttPolicy
inline const std::any ttPolicy{};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_ghostText_ghostTextView
