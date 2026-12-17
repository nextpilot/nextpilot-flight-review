// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/stickyScroll/browser/stickyScrollActions.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::stickyScroll_browser_stickyScrollActions {

class ToggleStickyScroll;
class FocusStickyScroll;
class SelectNextStickyScrollLine;
class SelectPreviousStickyScrollLine;
class GoToStickyScrollLine;
class SelectEditor;

// 对位 stickyScroll/browser/stickyScrollActions.ts :18 class ToggleStickyScroll
class ToggleStickyScroll
{
public:
    std::any id;
    std::any title;
    std::any mnemonicTitle;
    std::any metadata;
    std::any description;
    std::any category;
    std::any toggled;
    std::any condition;
    std::any menu;
};

// 对位 stickyScroll/browser/stickyScrollActions.ts :57 class FocusStickyScroll
class FocusStickyScroll
{
public:
    std::any id;
    std::any title;
    std::any mnemonicTitle;
    std::any precondition;
    std::any menu;
};

// 对位 stickyScroll/browser/stickyScrollActions.ts :78 class SelectNextStickyScrollLine
class SelectNextStickyScrollLine
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any keybinding;
    std::any primary;
};

// 对位 stickyScroll/browser/stickyScrollActions.ts :96 class SelectPreviousStickyScrollLine
class SelectPreviousStickyScrollLine
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any keybinding;
    std::any primary;
};

// 对位 stickyScroll/browser/stickyScrollActions.ts :114 class GoToStickyScrollLine
class GoToStickyScrollLine
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any keybinding;
    std::any primary;
};

// 对位 stickyScroll/browser/stickyScrollActions.ts :132 class SelectEditor
class SelectEditor
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any keybinding;
    std::any primary;
};

} // namespace nextpilot::plotscope::editor::stickyScroll_browser_stickyScrollActions
