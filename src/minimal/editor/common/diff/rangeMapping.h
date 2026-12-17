// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/rangeMapping.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::rangeMapping {

class LineRangeMapping;
class DetailedLineRangeMapping;
class RangeMapping;

// 对位 rangeMapping.ts :19 class LineRangeMapping
class LineRangeMapping
{
public:
    std::any original;
    std::any modified;
    std::any originalRange;
    std::any modifiedRange;
    std::any innerChanges;
};

// 对位 rangeMapping.ts :196 class DetailedLineRangeMapping
class DetailedLineRangeMapping
{
public:
    std::any innerChanges;
    std::any originalRange;
    std::any modifiedRange;
};

// 对位 rangeMapping.ts :243 class RangeMapping
class RangeMapping
{
public:
    std::any originalRange;
    std::any modifiedRange;
};

// 对位 rangeMapping.ts :322 function lineRangeMappingFromRangeMappings
inline std::any lineRangeMappingFromRangeMappings() { return {}; }

// 对位 rangeMapping.ts :361 function getLineRangeMapping
inline std::any getLineRangeMapping() { return {}; }

// 对位 rangeMapping.ts :398 function lineRangeMappingFromChange
inline std::any lineRangeMappingFromChange() { return {}; }

} // namespace nextpilot::plotscope::editor::rangeMapping
