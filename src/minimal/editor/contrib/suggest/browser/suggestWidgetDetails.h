// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/suggest/browser/suggestWidgetDetails.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::suggest_browser_suggestWidgetDetails {

class SuggestDetailsWidget;
struct TopLeftPosition;
class SuggestDetailsOverlay;

// 对位 suggest/browser/suggestWidgetDetails.ts :23 function canExpandCompletionItem
inline std::any canExpandCompletionItem() { return {}; }

// 对位 suggest/browser/suggestWidgetDetails.ts :27 class SuggestDetailsWidget
class SuggestDetailsWidget
{
public:
    std::any domNode;
    std::any onDidClose;
    std::any onDidChangeContents;
    std::any close;
    std::any scrollbar;
    std::any body;
    std::any header;
    std::any type;
    std::any docs;
    std::any editor;
    std::any alwaysConsumeMouseWheel;
    std::any verticalPadding;
    std::any horizontalPadding;
    std::any context;
    std::any sanitizerConfig;
    std::function<void()> asyncRenderCallback;
    double top;
    double left;
    std::any resizable;
    std::any added;
    std::optional<std::any> anchorBox;
    std::any preferAlignAtTop;
    std::optional<std::any> userSize;
    std::optional<std::any> topLeft;
    std::any widget;
};

// 对位 suggest/browser/suggestWidgetDetails.ts :265 interface TopLeftPosition
struct TopLeftPosition
{
    double top;
    double left;
};

// 对位 suggest/browser/suggestWidgetDetails.ts :270 class SuggestDetailsOverlay
class SuggestDetailsOverlay
{
public:
    std::any resizable;
    std::any added;
    std::optional<std::any> anchorBox;
    std::any preferAlignAtTop;
    std::optional<std::any> userSize;
    std::optional<std::any> topLeft;
    std::any widget;
    std::any editor;
    std::any top;
    std::any left;
};

} // namespace nextpilot::plotscope::editor::suggest_browser_suggestWidgetDetails
