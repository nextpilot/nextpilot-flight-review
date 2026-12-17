// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/gotoError/browser/gotoErrorWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::gotoError_browser_gotoErrorWidget {

class MessageWidget;
class MarkerNavigationWidget;

// 对位 gotoError/browser/gotoErrorWidget.ts :34 class MessageWidget
class MessageWidget
{
public:
    std::any lines;
    std::any longestLineLength;
    std::any editor;
    std::any messageBlock;
    std::any relatedBlock;
    std::any scrollable;
    std::any disposables;
    std::optional<std::any> codeLink;
    std::any parent;
    std::function<void()> onRelatedInformation;
    std::any openerService;
    std::any labelService;
    std::any horizontal;
    std::any vertical;
    std::any useShadows;
    std::any horizontalScrollbarSize;
    std::any verticalScrollbarSize;
};

// 对位 gotoError/browser/gotoErrorWidget.ts :230 class MarkerNavigationWidget
class MarkerNavigationWidget
{
public:
    std::any severity;
    std::optional<std::any> backgroundColor;
    std::any onDidSelectRelatedInformation;
    std::any editor;
    std::any arrowColor;
    std::any frameColor;
    std::any headerBackgroundColor;
    std::any primaryHeadingColor;
    std::any secondaryHeadingColor;
};

} // namespace nextpilot::plotscope::editor::gotoError_browser_gotoErrorWidget
