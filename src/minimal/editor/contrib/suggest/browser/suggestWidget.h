// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/suggest/browser/suggestWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::suggest_browser_suggestWidget {

// 对位 suggest/browser/suggestWidget.ts :56 const enum State
enum class State
{
    Hidden = 0,
    Loading = 1,
    Empty = 2,
    Open = 3,
    Frozen = 4,
    Details = 5,
    onDetailsKeyDown = 6,
};

struct ISelectedSuggestion;
class PersistedWidgetSize;
class SuggestWidget;
class SuggestContentWidget;

// 对位 suggest/browser/suggestWidget.ts :45 const editorSuggestWidgetForeground
inline const std::any editorSuggestWidgetForeground{};

// 对位 suggest/browser/suggestWidget.ts :48 const editorSuggestWidgetSelectedBackground
inline const std::any editorSuggestWidgetSelectedBackground{};

// 对位 suggest/browser/suggestWidget.ts :49 const editorSuggestWidgetFocusOutline
inline const std::any editorSuggestWidgetFocusOutline{};

// 对位 suggest/browser/suggestWidget.ts :66 interface ISelectedSuggestion
struct ISelectedSuggestion
{
    std::any item;
    double index;
    std::any model;
};

// 对位 suggest/browser/suggestWidget.ts :72 class PersistedWidgetSize
class PersistedWidgetSize
{
public:
    QString key;
    std::any service;
    std::any editor;
    std::any state;
    std::any isAuto;
    std::optional<std::any> currentSuggestionDetails;
    std::optional<std::any> focusedItem;
    std::any ignoreFocusEvents;
    std::optional<std::any> completionModel;
    std::optional<std::any> cappedHeight;
    std::any forceRenderingAbove;
    std::any explainMode;
    std::optional<std::any> measureContext;
    std::optional<std::any> fitContentWidth;
    std::any element;
    std::any messageElement;
    std::any listElement;
    std::any list;
    std::any status;
    std::any details;
    std::any contentWidget;
    std::any persistedSize;
    std::any ctxSuggestWidgetVisible;
    std::any ctxSuggestWidgetDetailsVisible;
    std::any ctxSuggestWidgetMultipleSuggestions;
    std::any ctxSuggestWidgetHasFocusedSuggestion;
    std::any ctxSuggestWidgetDetailsFocused;
    std::any onDidSelect;
    std::any onDidFocus;
    std::any onDidHide;
    std::any onDidShow;
    std::any onDetailsKeyDown;
    std::any currentSize;
    std::function<void()> getHeight;
    std::function<void()> getTemplateId;
    std::any alwaysConsumeMouseWheel;
    std::any useShadows;
    std::any mouseSupport;
    std::any multipleSelectionSupport;
    std::any accessibilityProvider;
    std::function<void()> getRole;
    std::function<void()> getWidgetAriaLabel;
    std::function<void()> getWidgetRole;
    std::function<void()> getAriaLabel;
    std::any listInactiveFocusBackground;
    std::any listInactiveFocusOutline;
    std::any item;
    std::any index;
    std::any model;
    std::any typicalHalfwidthCharacterWidth;
    std::any verticalPadding;
    std::any horizontalPadding;
    std::any defaultSize;
    std::optional<std::any> position;
    std::optional<std::any> preference;
    std::any added;
    std::any hidden;
    std::any widget;
};

// 对位 suggest/browser/suggestWidget.ts :105 class SuggestWidget
class SuggestWidget
{
public:
    std::any state;
    std::any isAuto;
    std::optional<std::any> currentSuggestionDetails;
    std::optional<std::any> focusedItem;
    std::any ignoreFocusEvents;
    std::optional<std::any> completionModel;
    std::optional<std::any> cappedHeight;
    std::any forceRenderingAbove;
    std::any explainMode;
    std::optional<std::any> measureContext;
    std::optional<std::any> fitContentWidth;
    std::any element;
    std::any messageElement;
    std::any listElement;
    std::any list;
    std::any status;
    std::any details;
    std::any contentWidget;
    std::any persistedSize;
    std::any ctxSuggestWidgetVisible;
    std::any ctxSuggestWidgetDetailsVisible;
    std::any ctxSuggestWidgetMultipleSuggestions;
    std::any ctxSuggestWidgetHasFocusedSuggestion;
    std::any ctxSuggestWidgetDetailsFocused;
    std::any onDidSelect;
    std::any onDidFocus;
    std::any onDidHide;
    std::any onDidShow;
    std::any onDetailsKeyDown;
    std::any editor;
    std::any currentSize;
    std::function<void()> getHeight;
    std::function<void()> getTemplateId;
    std::any alwaysConsumeMouseWheel;
    std::any useShadows;
    std::any mouseSupport;
    std::any multipleSelectionSupport;
    std::any accessibilityProvider;
    std::function<void()> getRole;
    std::function<void()> getWidgetAriaLabel;
    std::function<void()> getWidgetRole;
    std::function<void()> getAriaLabel;
    std::any listInactiveFocusBackground;
    std::any listInactiveFocusOutline;
    std::any item;
    std::any index;
    std::any model;
    std::any typicalHalfwidthCharacterWidth;
    std::any verticalPadding;
    std::any horizontalPadding;
    std::any defaultSize;
    std::optional<std::any> position;
    std::optional<std::any> preference;
    std::any added;
    std::any hidden;
    std::any widget;
};

// 对位 suggest/browser/suggestWidget.ts :1028 class SuggestContentWidget
class SuggestContentWidget
{
public:
    std::optional<std::any> position;
    std::optional<std::any> preference;
    std::any added;
    std::any hidden;
    std::any widget;
    std::any editor;
};

} // namespace nextpilot::plotscope::editor::suggest_browser_suggestWidget
