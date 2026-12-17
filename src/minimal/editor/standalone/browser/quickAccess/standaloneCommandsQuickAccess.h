// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/quickAccess/standaloneCommandsQuickAccess.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_quickAccess_standaloneCommandsQuickAccess {

class StandaloneCommandsQuickAccessProvider;
class GotoLineAction;

// 对位 browser/quickAccess/standaloneCommandsQuickAccess.ts :24 class StandaloneCommandsQuickAccessProvider
class StandaloneCommandsQuickAccessProvider
{
public:
    // 行为由对位基准承载
};

// 对位 browser/quickAccess/standaloneCommandsQuickAccess.ts :52 class GotoLineAction
class GotoLineAction
{
public:
    std::any id;
    std::any label;
    std::any alias;
    std::any precondition;
    std::any kbOpts;
    std::any kbExpr;
    std::any primary;
    std::any weight;
    std::any contextMenuOpts;
    std::any group;
    std::any order;
};

} // namespace nextpilot::plotscope::editor::browser_quickAccess_standaloneCommandsQuickAccess
