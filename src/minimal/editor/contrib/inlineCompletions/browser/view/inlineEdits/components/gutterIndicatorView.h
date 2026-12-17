// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/inlineCompletions/browser/view/inlineEdits/components/gutterIndicatorView.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_components_gutterIndicatorView {

struct GutterIndicatorCustomization;
class InlineEditsGutterIndicatorData;
class InlineSuggestionGutterMenuData;
class SimpleInlineSuggestModel;
class InlineEditsGutterIndicator;

// 对位 inlineCompletions/browser/view/inlineEdits/components/gutterIndicatorView.ts :42 interface GutterIndicatorCustomization
struct GutterIndicatorCustomization
{
    std::optional<std::any> icon;
};

// 对位 inlineCompletions/browser/view/inlineEdits/components/gutterIndicatorView.ts :47 class InlineEditsGutterIndicatorData
class InlineEditsGutterIndicatorData
{
public:
    std::any gutterMenuData;
    std::any originalRange;
    std::any model;
    std::any altAction;
    std::optional<std::any> customization;
};

// 对位 inlineCompletions/browser/view/inlineEdits/components/gutterIndicatorView.ts :57 class InlineSuggestionGutterMenuData
class InlineSuggestionGutterMenuData
{
public:
    std::any action;
    std::any displayName;
    std::any extensionCommands;
    std::any alternativeAction;
    std::any modelInfo;
    std::function<void()> setModelId;
    std::any extensionCommandsOnly;
};

// 对位 inlineCompletions/browser/view/inlineEdits/components/gutterIndicatorView.ts :83 class SimpleInlineSuggestModel
class SimpleInlineSuggestModel
{
public:
    std::function<void()> accept;
    std::function<void()> jump;
};

// 对位 inlineCompletions/browser/view/inlineEdits/components/gutterIndicatorView.ts :100 class InlineEditsGutterIndicator
class InlineEditsGutterIndicator
{
public:
    std::any onDidCloseWithCommand;
    std::any editorObs;
    std::any data;
    std::any tabAction;
    std::any verticalOffset;
    std::any isHoveringOverInlineEdit;
    std::any focusIsInMenu;
    std::any domNode;
    std::any position;
    std::any allowEditorOverflow;
    std::any minContentWidthInPx;
    std::any isHoveredOverInlineEditDebounced;
    std::any background;
    std::any foreground;
    std::any border;
    std::any outline;
    std::any outlineOffset;
    std::any offset;
    std::any lineOffsetRange;
    double firstLineNumberWithDigitCount;
    double topOfLineNumber;
    double usableWidthLeftOfLineNumber;
    std::any icon;
    std::any iconDirection;
    std::any iconVisible;
    std::any isHoverVisible;
    std::any isHoveredOverIconDebounced;
    std::any isHoveredOverIcon;
    std::any target;
    std::any content;
    std::any class_;
    std::any style;
    std::any overflow;
    std::any borderRadius;
    std::any ref;
    std::any tabIndex;
    std::function<void()> onclick;
    std::function<void()> onmouseenter;
    std::function<void()> onmouseleave;
    std::any cursor;
    std::any zIndex;
    std::any backgroundColor;
    std::any boxSizing;
    std::any display;
    std::any justifyContent;
    std::any transition;
    std::any className;
    std::any lineHeight;
    std::any alignItems;
    std::any width;
    std::any height;
    std::any color;
    std::any transform;
    std::any opacity;
    std::any marginRight;
    std::any right;
};

} // namespace nextpilot::plotscope::editor::inlineCompletions_browser_view_inlineEdits_components_gutterIndicatorView
