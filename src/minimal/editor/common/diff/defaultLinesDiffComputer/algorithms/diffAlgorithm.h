// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/defaultLinesDiffComputer/algorithms/diffAlgorithm.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_algorithms_diffAlgorithm {

struct IDiffAlgorithm;
class DiffAlgorithmResult;
class SequenceDiff;
class OffsetPair;
struct ISequence;
struct ITimeout;
class InfiniteTimeout;
class DateTimeout;

// 对位 defaultLinesDiffComputer/algorithms/diffAlgorithm.ts :13 interface IDiffAlgorithm
struct IDiffAlgorithm
{
};

// 对位 defaultLinesDiffComputer/algorithms/diffAlgorithm.ts :17 class DiffAlgorithmResult
class DiffAlgorithmResult
{
public:
    std::any diffs;
    std::any hitTimeout;
};

// 对位 defaultLinesDiffComputer/algorithms/diffAlgorithm.ts :36 class SequenceDiff
class SequenceDiff
{
public:
    std::any seq1Range;
    std::any seq2Range;
};

// 对位 defaultLinesDiffComputer/algorithms/diffAlgorithm.ts :127 class OffsetPair
class OffsetPair
{
public:
    std::any offset1;
    std::any offset2;
};

// 对位 defaultLinesDiffComputer/algorithms/diffAlgorithm.ts :153 interface ISequence
struct ISequence
{
};

// 对位 defaultLinesDiffComputer/algorithms/diffAlgorithm.ts :172 interface ITimeout
struct ITimeout
{
};

// 对位 defaultLinesDiffComputer/algorithms/diffAlgorithm.ts :176 class InfiniteTimeout
class InfiniteTimeout
{
public:
    // 行为由对位基准承载
};

// 对位 defaultLinesDiffComputer/algorithms/diffAlgorithm.ts :184 class DateTimeout
class DateTimeout
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::defaultLinesDiffComputer_algorithms_diffAlgorithm
