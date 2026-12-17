// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/lineSelection/browser/lineSelection.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::lineSelection_browser_lineSelection {

struct ExpandLinesSelectionArgs;
class ExpandLineSelectionAction;

// 对位 lineSelection/browser/lineSelection.ts :15 interface ExpandLinesSelectionArgs
struct ExpandLinesSelectionArgs
{
    std::optional<QString> source;
};

// 对位 lineSelection/browser/lineSelection.ts :19 class ExpandLineSelectionAction
class ExpandLineSelectionAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any weight;
    std::any kbExpr;
    std::any primary;
};

} // namespace nextpilot::plotscope::editor::lineSelection_browser_lineSelection
