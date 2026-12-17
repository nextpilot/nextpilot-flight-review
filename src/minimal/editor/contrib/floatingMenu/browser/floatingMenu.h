// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/floatingMenu/browser/floatingMenu.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::floatingMenu_browser_floatingMenu {

class FloatingEditorToolbar;
class FloatingEditorToolbarWidget;

// 对位 floatingMenu/browser/floatingMenu.ts :21 class FloatingEditorToolbar
class FloatingEditorToolbar
{
public:
    std::any editor;
    std::any allowEditorOverflow;
    std::any domNode;
    std::any minContentWidthInPx;
    std::any position;
    std::any preference;
    std::any element;
    std::any hasActions;
    std::any menuId;
    std::any scopedContextKeyService;
    std::any toolbarContext;
    std::function<void()> actionViewItemProvider;
    std::any hiddenItemStrategy;
    std::any menuOptions;
    std::any shouldForwardArgs;
    std::any telemetrySource;
    std::any toolbarOptions;
    std::function<void()> primaryGroup;
    std::any useSeparatorsInPrimaryActions;
};

// 对位 floatingMenu/browser/floatingMenu.ts :62 class FloatingEditorToolbarWidget
class FloatingEditorToolbarWidget
{
public:
    std::any element;
    std::any hasActions;
    std::any menuId;
    std::any scopedContextKeyService;
    std::any toolbarContext;
    std::function<void()> actionViewItemProvider;
    std::any hiddenItemStrategy;
    std::any menuOptions;
    std::any shouldForwardArgs;
    std::any telemetrySource;
    std::any toolbarOptions;
    std::function<void()> primaryGroup;
    std::any useSeparatorsInPrimaryActions;
};

} // namespace nextpilot::plotscope::editor::floatingMenu_browser_floatingMenu
