// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/hover/browser/contentHoverStatusBar.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::hover_browser_contentHoverStatusBar {

class EditorHoverStatusBar;

// 对位 hover/browser/contentHoverStatusBar.ts :15 class EditorHoverStatusBar
class EditorHoverStatusBar
{
public:
    std::any hoverElement;
    std::vector<std::any> actions;
    std::any actionsElement;
    std::any hasContent;
    std::any actionOptions;
    QString label;
    std::optional<std::any> iconClass;
    QString commandId;
};

} // namespace nextpilot::plotscope::editor::hover_browser_contentHoverStatusBar
