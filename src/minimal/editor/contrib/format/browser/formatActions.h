// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/format/browser/formatActions.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::format_browser_formatActions {

class FormatOnType;
class FormatOnPaste;
class FormatDocumentAction;
class FormatSelectionAction;

// 对位 format/browser/formatActions.ts :31 class FormatOnType
class FormatOnType
{
public:
    std::any editor;
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any linux;
    std::any weight;
    std::any contextMenuOpts;
    std::any group;
    std::any order;
    std::any when;
};

// 对位 format/browser/formatActions.ts :157 class FormatOnPaste
class FormatOnPaste
{
public:
    std::any editor;
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any linux;
    std::any weight;
    std::any contextMenuOpts;
    std::any group;
    std::any order;
    std::any when;
};

// 对位 format/browser/formatActions.ts :214 class FormatDocumentAction
class FormatDocumentAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any linux;
    std::any weight;
    std::any contextMenuOpts;
    std::any group;
    std::any order;
};

// 对位 format/browser/formatActions.ts :246 class FormatSelectionAction
class FormatSelectionAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
    std::any contextMenuOpts;
    std::any when;
    std::any group;
    std::any order;
};

} // namespace nextpilot::plotscope::editor::format_browser_formatActions
