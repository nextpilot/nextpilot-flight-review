// 本文件对位 VSCode 1.148.0 src/vs/editor/common/editorAction.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::editorAction {

class InternalEditorAction;

// 对位 editorAction.ts :10 class InternalEditorAction
class InternalEditorAction
{
public:
    std::any id;
    std::any label;
    std::any alias;
    std::any metadata;
    std::any precondition;
    std::function<void()> run;
    std::any contextKeyService;
};

} // namespace nextpilot::plotscope::editor::editorAction
