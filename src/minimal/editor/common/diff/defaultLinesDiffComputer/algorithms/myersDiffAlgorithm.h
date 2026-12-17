// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/defaultLinesDiffComputer/algorithms/myersDiffAlgorithm.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_algorithms_myersDiffAlgorithm {

class MyersDiffAlgorithm;
class SnakePath;
class FastInt32Array;
template <typename T> class FastArrayNegativeIndices;

// 对位 defaultLinesDiffComputer/algorithms/myersDiffAlgorithm.ts :12 class MyersDiffAlgorithm
class MyersDiffAlgorithm
{
public:
    std::any loop;
    std::any prev;
    std::any x;
    std::any y;
    double length;
    std::any positiveArr;
    std::any negativeArr;
};

// 对位 defaultLinesDiffComputer/algorithms/myersDiffAlgorithm.ts :106 class SnakePath
class SnakePath
{
public:
    std::any prev;
    std::any x;
    std::any y;
    double length;
};

// 对位 defaultLinesDiffComputer/algorithms/myersDiffAlgorithm.ts :119 class FastInt32Array
class FastInt32Array
{
public:
    std::any positiveArr;
    std::any negativeArr;
};

// 对位 defaultLinesDiffComputer/algorithms/myersDiffAlgorithm.ts :155 class FastArrayNegativeIndices
template <typename T> class FastArrayNegativeIndices
{
public:
    std::vector<std::any> positiveArr;
    std::vector<std::any> negativeArr;
};

} // namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_algorithms_myersDiffAlgorithm
