// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/suggest/browser/suggestWidgetRenderer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::suggest_browser_suggestWidgetRenderer {

struct ISuggestionTemplateData;
class ItemRenderer;

// 对位 suggest/browser/suggestWidgetRenderer.ts :61 interface ISuggestionTemplateData
struct ISuggestionTemplateData
{
    std::any root;
    std::any left;
    std::any right;
    std::any icon;
    std::any colorspan;
    std::any iconLabel;
    std::any iconContainer;
    std::any parametersLabel;
    std::any qualifierLabel;
    std::any detailsLabel;
    std::any readMore;
    std::any disposables;
    std::function<void()> configureFont;
};

// 对位 suggest/browser/suggestWidgetRenderer.ts :88 class ItemRenderer
class ItemRenderer
{
public:
    std::any onDidToggleDetails;
    std::any editor;
    std::any labelEscapeNewLines;
    std::any matches;
};

} // namespace nextpilot::plotscope::editor::suggest_browser_suggestWidgetRenderer
