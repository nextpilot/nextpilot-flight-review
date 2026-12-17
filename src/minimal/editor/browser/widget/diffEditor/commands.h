// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/commands.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_commands {

class ToggleCollapseUnchangedRegions;
class ToggleShowMovedCodeBlocks;
class ToggleUseInlineViewWhenSpaceIsLimited;
class SwitchSide;
class ExitCompareMove;
class CollapseAllUnchangedRegions;
class ShowAllUnchangedRegions;
class RevertHunkOrSelection;
class AccessibleDiffViewerNext;
class AccessibleDiffViewerPrev;

// 对位 widget/diffEditor/commands.ts :25 class ToggleCollapseUnchangedRegions
class ToggleCollapseUnchangedRegions
{
public:
    std::any id;
    std::any title;
    std::any icon;
    std::any toggled;
    std::any precondition;
    std::any menu;
    std::any when;
    std::any order;
    std::any group;
};

// 对位 widget/diffEditor/commands.ts :49 class ToggleShowMovedCodeBlocks
class ToggleShowMovedCodeBlocks
{
public:
    std::any id;
    std::any title;
    std::any precondition;
};

// 对位 widget/diffEditor/commands.ts :65 class ToggleUseInlineViewWhenSpaceIsLimited
class ToggleUseInlineViewWhenSpaceIsLimited
{
public:
    std::any id;
    std::any title;
    std::any precondition;
};

// 对位 widget/diffEditor/commands.ts :83 class SwitchSide
class SwitchSide
{
public:
    std::any id;
    std::any title;
    std::any icon;
    std::any precondition;
    std::any f1;
    std::any category;
};

// 对位 widget/diffEditor/commands.ts :107 class ExitCompareMove
class ExitCompareMove
{
public:
    std::any id;
    std::any title;
    std::any icon;
    std::any precondition;
    std::any f1;
    std::any category;
    std::any keybinding;
    std::any weight;
    std::any primary;
};

// 对位 widget/diffEditor/commands.ts :131 class CollapseAllUnchangedRegions
class CollapseAllUnchangedRegions
{
public:
    std::any id;
    std::any title;
    std::any icon;
    std::any precondition;
    std::any f1;
    std::any category;
};

// 对位 widget/diffEditor/commands.ts :151 class ShowAllUnchangedRegions
class ShowAllUnchangedRegions
{
public:
    std::any id;
    std::any title;
    std::any icon;
    std::any precondition;
    std::any f1;
    std::any category;
};

// 对位 widget/diffEditor/commands.ts :171 class RevertHunkOrSelection
class RevertHunkOrSelection
{
public:
    std::any id;
    std::any title;
    std::any f1;
    std::any category;
    std::any precondition;
};

// 对位 widget/diffEditor/commands.ts :205 class AccessibleDiffViewerNext
class AccessibleDiffViewerNext
{
public:
    std::any id;
    std::any title;
    std::any category;
    std::any precondition;
    std::any keybinding;
    std::any primary;
    std::any weight;
    std::any f1;
};

// 对位 widget/diffEditor/commands.ts :228 class AccessibleDiffViewerPrev
class AccessibleDiffViewerPrev
{
public:
    std::any id;
    std::any title;
    std::any category;
    std::any precondition;
    std::any keybinding;
    std::any primary;
    std::any weight;
    std::any f1;
};

// 对位 widget/diffEditor/commands.ts :251 function findDiffEditor
inline std::any findDiffEditor() { return {}; }

// 对位 widget/diffEditor/commands.ts :264 function findFocusedDiffEditor
inline std::any findFocusedDiffEditor() { return {}; }

// 对位 widget/diffEditor/commands.ts :286 function findDiffEditorContainingCodeEditor
inline std::any findDiffEditorContainingCodeEditor() { return {}; }

} // namespace nextpilot::plotscope::editor::widget_diffEditor_commands
