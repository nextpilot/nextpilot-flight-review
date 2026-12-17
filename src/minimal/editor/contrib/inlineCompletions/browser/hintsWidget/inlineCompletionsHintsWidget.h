// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/hintsWidget/inlineCompletionsHintsWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_hintsWidget_inlineCompletionsHintsWidget {

class InlineCompletionsHintsWidget;
class InlineSuggestionHintsContentWidget;
class ActionViewItemWithClassName;
class StatusBarViewItem;
class CustomizedMenuWorkbenchToolBar;

// 对位 inlineCompletions/browser/hintsWidget/inlineCompletionsHintsWidget.ts :40 class InlineCompletionsHintsWidget
class InlineCompletionsHintsWidget
{
public:
    std::any sessionPosition;
    std::any editor;
    std::any model;
};

// 对位 inlineCompletions/browser/hintsWidget/inlineCompletionsHintsWidget.ts :121 class InlineSuggestionHintsContentWidget
class InlineSuggestionHintsContentWidget
{
public:
    std::any toolBar;
    std::any editor;
    std::any withBorder;
    std::any position;
    std::any currentSuggestionIdx;
    std::any suggestionCount;
    std::any extraCommands;
    std::any warning;
    std::function<void()> relayout;
    std::any class_;
    std::any style;
    std::any maxWidth;
    std::any margin;
    std::any marginBottom;
    std::any display;
    std::any menuOptions;
    std::any toolbarOptions;
    std::function<void()> actionViewItemProvider;
    std::any telemetrySource;
    std::any id;
    std::any enabled;
    std::any tooltip;
    std::any label;
    std::function<void()> run;
    std::any preference;
    std::any positionAffinity;
    std::any className;
    std::vector<std::any> additionalActions;
    std::vector<std::any> prependedPrimaryActions;
    std::vector<std::any> additionalPrimaryActions;
    std::any container;
    std::any menuId;
    std::any options2;
};

// 对位 inlineCompletions/browser/hintsWidget/inlineCompletionsHintsWidget.ts :326 class ActionViewItemWithClassName
class ActionViewItemWithClassName
{
public:
    std::any className;
    std::vector<std::any> additionalActions;
    std::vector<std::any> prependedPrimaryActions;
    std::vector<std::any> additionalPrimaryActions;
    std::any container;
    std::any menuId;
    std::any options2;
};

// 对位 inlineCompletions/browser/hintsWidget/inlineCompletionsHintsWidget.ts :345 class StatusBarViewItem
class StatusBarViewItem
{
public:
    std::vector<std::any> additionalActions;
    std::vector<std::any> prependedPrimaryActions;
    std::vector<std::any> additionalPrimaryActions;
    std::any container;
    std::any menuId;
    std::any options2;
};

// 对位 inlineCompletions/browser/hintsWidget/inlineCompletionsHintsWidget.ts :367 class CustomizedMenuWorkbenchToolBar
class CustomizedMenuWorkbenchToolBar
{
public:
    std::vector<std::any> additionalActions;
    std::vector<std::any> prependedPrimaryActions;
    std::vector<std::any> additionalPrimaryActions;
    std::any container;
    std::any menuId;
    std::any options2;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_hintsWidget_inlineCompletionsHintsWidget
