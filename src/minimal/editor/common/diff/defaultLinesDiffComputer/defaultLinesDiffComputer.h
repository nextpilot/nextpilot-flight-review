// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/defaultLinesDiffComputer/defaultLinesDiffComputer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_defaultLinesDiffComputer {

class DefaultLinesDiffComputer;

// 对位 defaultLinesDiffComputer/defaultLinesDiffComputer.ts :23 class DefaultLinesDiffComputer
class DefaultLinesDiffComputer
{
public:
    std::any changes;
    std::any originalLines;
    std::any modifiedLines;
    std::any hashedOriginalLines;
    std::any hashedModifiedLines;
    std::any timeout;
    std::any considerWhitespaceChanges;
    std::any options;
    std::any mappings;
};

} // namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_defaultLinesDiffComputer
