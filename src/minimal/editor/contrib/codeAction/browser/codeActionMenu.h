// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/codeAction/browser/codeActionMenu.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::codeAction_browser_codeActionMenu {

struct ActionGroup;

// 对位 codeAction/browser/codeActionMenu.ts :17 interface ActionGroup
struct ActionGroup
{
    std::any kind;
    QString title;
    std::optional<std::any> icon;
};

// 对位 codeAction/browser/codeActionMenu.ts :36 function toMenuItems
inline std::any toMenuItems() { return {}; }

} // namespace nextpilot::plotscope::editor::codeAction_browser_codeActionMenu
