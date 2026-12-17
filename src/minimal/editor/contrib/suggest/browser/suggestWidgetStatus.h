// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/suggest/browser/suggestWidgetStatus.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::suggest_browser_suggestWidgetStatus {

struct ISuggestWidgetStatusOptions;
class SuggestWidgetStatus;

// 对位 suggest/browser/suggestWidgetStatus.ts :15 interface ISuggestWidgetStatusOptions
struct ISuggestWidgetStatusOptions
{
    std::optional<bool> showIconsNoKeybindings;
};

// 对位 suggest/browser/suggestWidgetStatus.ts :23 class SuggestWidgetStatus
class SuggestWidgetStatus
{
public:
    std::any element;
    std::any leftActions;
    std::any rightActions;
    std::any container;
    std::any menuId;
    std::any options;
};

} // namespace nextpilot::plotscope::editor::suggest_browser_suggestWidgetStatus
