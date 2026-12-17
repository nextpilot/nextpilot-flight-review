// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/controller/editContext/editContext.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::controller_editContext_editContext {

class AbstractEditContext;

// 对位 controller/editContext/editContext.ts :13 class AbstractEditContext
class AbstractEditContext
{
public:
    std::any onWillCopy;
    std::any onWillCut;
    std::any onWillPaste;
};

} // namespace nextpilot::plotscope::editor::controller_editContext_editContext
