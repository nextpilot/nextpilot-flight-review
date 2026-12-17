// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/fixedArray.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::fixedArray {

template <typename T> class FixedArray;

// 对位 fixedArray.ts :12 class FixedArray
template <typename T> class FixedArray
{
public:
    std::vector<std::any> store;
    std::any default_;
};

} // namespace nextpilot::plotscope::editor::fixedArray
