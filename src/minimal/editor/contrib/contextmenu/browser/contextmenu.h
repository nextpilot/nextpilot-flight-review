// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/contextmenu/browser/contextmenu.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::contextmenu_browser_contextmenu {

class ContextMenuController;
class ShowContextMenu;

// 对位 contextmenu/browser/contextmenu.ts :31 class ContextMenuController
class ContextMenuController
{
public:
    std::any contextMenuIsBeingShownCount;
    std::any editor;
    std::any domForShadowRoot;
    std::any useWindowContainerForShadowRoot;
    std::function<void()> getAnchor;
    std::function<void()> getActions;
    std::function<void()> getActionViewItem;
    std::function<void()> getKeyBinding;
    std::function<void()> onHide;
    std::any id;
    std::any label;
    std::any tooltip;
    std::any class_;
    std::any enabled;
    std::any checked;
    std::any run;
    std::any value;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
};

// 对位 contextmenu/browser/contextmenu.ts :397 class ShowContextMenu
class ShowContextMenu
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
};

} // namespace nextpilot::plotscope::editor::contextmenu_browser_contextmenu
