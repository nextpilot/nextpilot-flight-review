// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/prefixSumComputer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::prefixSumComputer {

class PrefixSumComputer;
class ConstantTimePrefixSumComputer;
class PrefixSumIndexOfResult;

// 对位 prefixSumComputer.ts :9 class PrefixSumComputer
class PrefixSumComputer
{
public:
    std::any values;
    std::any prefixSum;
    std::any prefixSumValidIndex;
    bool isValid;
    double validEndIndex;
    std::vector<double> indexBySum;
    std::any prefixSumIndexOfResultBrand;
    std::any index;
    double remainder;
};

// 对位 prefixSumComputer.ts :189 class ConstantTimePrefixSumComputer
class ConstantTimePrefixSumComputer
{
public:
    std::vector<double> values;
    bool isValid;
    double validEndIndex;
    std::vector<double> prefixSum;
    std::vector<double> indexBySum;
    std::any prefixSumIndexOfResultBrand;
    std::any index;
    double remainder;
};

// 对位 prefixSumComputer.ts :298 class PrefixSumIndexOfResult
class PrefixSumIndexOfResult
{
public:
    std::any prefixSumIndexOfResultBrand;
    std::any index;
    double remainder;
};

} // namespace nextpilot::plotscope::editor::prefixSumComputer
