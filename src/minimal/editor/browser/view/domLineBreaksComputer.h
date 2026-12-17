// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/view/domLineBreaksComputer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::view_domLineBreaksComputer {

// 对位 view/domLineBreaksComputer.ts :212 const enum Constants
enum class Constants
{
    SPAN_MODULO_LIMIT = 16384,
};

class DOMLineBreaksComputerFactory;

// 对位 view/domLineBreaksComputer.ts :20 class DOMLineBreaksComputerFactory
class DOMLineBreaksComputerFactory
{
public:
    std::function<void()> addRequest;
    std::function<void()> finalize;
};

} // namespace nextpilot::plotscope::editor::view_domLineBreaksComputer
