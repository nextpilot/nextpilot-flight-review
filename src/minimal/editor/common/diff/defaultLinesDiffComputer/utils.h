// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/defaultLinesDiffComputer/utils.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_utils {

template <typename T> class Array2D;
class LineRangeFragment;

// 对位 defaultLinesDiffComputer/utils.ts :10 class Array2D
template <typename T> class Array2D
{
public:
    std::vector<std::any> array;
};

// 对位 defaultLinesDiffComputer/utils.ts :26 function isSpace
inline std::any isSpace() { return {}; }

// 对位 defaultLinesDiffComputer/utils.ts :30 class LineRangeFragment
class LineRangeFragment
{
public:
    double totalCount;
    std::vector<std::any> histogram;
    std::any range;
    std::any lines;
    std::any source;
};

} // namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_utils
