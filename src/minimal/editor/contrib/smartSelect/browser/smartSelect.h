// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/smartSelect/browser/smartSelect.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::smartSelect_browser_smartSelect {

class SelectionRanges;
class SmartSelectController;
class AbstractSmartSelect;
class GrowSelectionAction;
class ShrinkSelectionAction;
struct SelectionRangesOptions;

// 对位 smartSelect/browser/smartSelect.ts :33 class SelectionRanges
class SelectionRanges
{
public:
    std::any index;
    std::vector<std::any> ranges;
    std::optional<std::vector<std::any>> state;
    std::optional<std::any> selectionListener;
    std::any ignoreSelection;
    std::any editor;
    bool forward;
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any mac;
    std::any secondary;
    std::any weight;
    std::any menuOpts;
    std::any menuId;
    std::any group;
    std::any title;
    std::any order;
    bool selectLeadingAndTrailingWhitespace;
    bool selectSubwords;
};

// 对位 smartSelect/browser/smartSelect.ts :54 class SmartSelectController
class SmartSelectController
{
public:
    std::optional<std::vector<std::any>> state;
    std::optional<std::any> selectionListener;
    std::any ignoreSelection;
    std::any editor;
    bool forward;
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any mac;
    std::any secondary;
    std::any weight;
    std::any menuOpts;
    std::any menuId;
    std::any group;
    std::any title;
    std::any order;
    bool selectLeadingAndTrailingWhitespace;
    bool selectSubwords;
};

// 对位 smartSelect/browser/smartSelect.ts :133 class AbstractSmartSelect
class AbstractSmartSelect
{
public:
    bool forward;
};

// 对位 smartSelect/browser/smartSelect.ts :150 class GrowSelectionAction
class GrowSelectionAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any mac;
    std::any secondary;
    std::any weight;
    std::any menuOpts;
    std::any menuId;
    std::any group;
    std::any title;
    std::any order;
};

// 对位 smartSelect/browser/smartSelect.ts :178 class ShrinkSelectionAction
class ShrinkSelectionAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any mac;
    std::any secondary;
    std::any weight;
    std::any menuOpts;
    std::any menuId;
    std::any group;
    std::any title;
    std::any order;
};

// 对位 smartSelect/browser/smartSelect.ts :207 interface SelectionRangesOptions
struct SelectionRangesOptions
{
    bool selectLeadingAndTrailingWhitespace;
    bool selectSubwords;
};

} // namespace nextpilot::plotscope::editor::smartSelect_browser_smartSelect
