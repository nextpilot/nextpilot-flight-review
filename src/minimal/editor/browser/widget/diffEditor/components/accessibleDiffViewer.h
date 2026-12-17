// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/diffEditor/components/accessibleDiffViewer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_diffEditor_components_accessibleDiffViewer {

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :287 enum LineType
enum class LineType
{
    Header = 0,
    Unchanged = 1,
    Deleted = 2,
    Added = 3,
};

struct IAccessibleDiffViewerModel;
class AccessibleDiffViewer;
class ViewModel;
class ViewElementGroup;
class HeaderViewElement;
class DeletedLineViewElement;
class AddedLineViewElement;
class UnchangedLineViewElement;
class View;
class AccessibleDiffViewerModelFromEditors;

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :42 interface IAccessibleDiffViewerModel
struct IAccessibleDiffViewerModel
{
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :63 class AccessibleDiffViewer
class AccessibleDiffViewer
{
public:
    std::any parentNode;
    std::any visible;
    std::function<void()> setVisible;
    std::any canClose;
    std::any width;
    std::any height;
    std::any diffs;
    std::any models;
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :115 class ViewModel
class ViewModel
{
public:
    std::any groups;
    std::any currentGroup;
    std::any currentGroupIndex;
    std::any currentElement;
    std::any diffs;
    std::any models;
    std::function<void()> setVisible;
    std::any canClose;
    std::any range;
    std::any lines;
    std::any diff;
    std::any originalLineNumber;
    std::any modifiedLineNumber;
    std::any domNode;
    std::any content;
    std::any scrollbar;
    std::any actionBar;
    std::any element;
    std::any model;
    std::any width;
    std::any height;
    std::any id;
    std::any label;
    std::any class_;
    std::any enabled;
    std::any run;
    std::any key;
    std::any comment;
    std::any item;
    std::any lineHeight;
    std::any originalOptions;
    std::any modifiedOptions;
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :294 class ViewElementGroup
class ViewElementGroup
{
public:
    std::any range;
    std::any lines;
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :303 class HeaderViewElement
class HeaderViewElement
{
public:
    // 行为由对位基准承载
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :307 class DeletedLineViewElement
class DeletedLineViewElement
{
public:
    std::any diff;
    std::any originalLineNumber;
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :319 class AddedLineViewElement
class AddedLineViewElement
{
public:
    std::any diff;
    std::any modifiedLineNumber;
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :331 class UnchangedLineViewElement
class UnchangedLineViewElement
{
public:
    std::any originalLineNumber;
    std::any modifiedLineNumber;
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :340 class View
class View
{
public:
    std::any domNode;
    std::any content;
    std::any scrollbar;
    std::any actionBar;
    std::any element;
    std::any model;
    std::any width;
    std::any height;
    std::any models;
    std::any id;
    std::any label;
    std::any class_;
    std::any enabled;
    std::any run;
    std::any key;
    std::any comment;
    std::any item;
    std::any lineHeight;
    std::any originalOptions;
    std::any modifiedOptions;
};

// 对位 widget/diffEditor/components/accessibleDiffViewer.ts :693 class AccessibleDiffViewerModelFromEditors
class AccessibleDiffViewerModelFromEditors
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::widget_diffEditor_components_accessibleDiffViewer
