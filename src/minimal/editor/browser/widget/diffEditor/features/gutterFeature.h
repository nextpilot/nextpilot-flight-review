// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/features/gutterFeature.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_features_gutterFeature {

class DiffEditorGutter;
class DiffGutterItem;
class DiffToolBar;
struct DiffEditorSelectionHunkToolbarContext;

// 对位 widget/diffEditor/features/gutterFeature.ts :37 class DiffEditorGutter
class DiffEditorGutter
{
public:
    std::any diffEditorRoot;
    std::any diffModel;
    std::any editors;
    std::any options;
    std::any sashLayout;
    std::any boundarySashes;
    std::any rangeMappings;
    std::function<void()> getIntersectingGutterItems;
    std::function<void()> createView;
    std::any mapping;
    std::any showAlways;
    std::any menuId;
    std::any rangeOverride;
    std::any originalUri;
    std::any modifiedUri;
    std::any item;
    std::any target;
    std::any gutter;
    std::any orientation;
    std::any toolbarOptions;
    std::any primaryGroup;
    std::any overflowBehavior;
    std::any hiddenItemStrategy;
    std::any actionRunner;
    std::any originalWithModifiedChanges;
    std::any menuOptions;
    std::any shouldForwardArgs;
    std::any lastItemRange;
    std::any lastViewRange;
};

// 对位 widget/diffEditor/features/gutterFeature.ts :192 class DiffGutterItem
class DiffGutterItem
{
public:
    std::any mapping;
    std::any showAlways;
    std::any menuId;
    std::any rangeOverride;
    std::any originalUri;
    std::any modifiedUri;
};

// 对位 widget/diffEditor/features/gutterFeature.ts :207 class DiffToolBar
class DiffToolBar
{
public:
    std::any item;
    std::any target;
    std::any gutter;
    std::any orientation;
    std::any toolbarOptions;
    std::any primaryGroup;
    std::any overflowBehavior;
    std::any hiddenItemStrategy;
    std::any actionRunner;
    std::any originalWithModifiedChanges;
    std::any originalUri;
    std::any modifiedUri;
    std::any menuOptions;
    std::any shouldForwardArgs;
    std::any lastItemRange;
    std::any lastViewRange;
    std::any mapping;
};

// 对位 widget/diffEditor/features/gutterFeature.ts :321 interface DiffEditorSelectionHunkToolbarContext
struct DiffEditorSelectionHunkToolbarContext
{
    std::any mapping;
    QString originalWithModifiedChanges;
    std::any modifiedUri;
    std::any originalUri;
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_features_gutterFeature
