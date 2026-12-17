// 本文件对位 VSCode 1.148.0 src/vs/editor/common/viewLayout/linePart.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::viewLayout_linePart {

// 对位 viewLayout/linePart.ts :6 const enum LinePartMetadata
enum class LinePartMetadata
{
    IS_WHITESPACE = 1,
    PSEUDO_BEFORE = 2,
    PSEUDO_AFTER = 4,
};

class LinePart;

// 对位 viewLayout/linePart.ts :16 class LinePart
class LinePart
{
public:
    std::any linePartBrand;
    std::any endIndex;
    std::any type;
    std::any metadata;
    bool containsRTL;
};

} // namespace nextpilot::plotscope::editor::viewLayout_linePart
