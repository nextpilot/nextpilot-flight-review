// 本文件对位 VSCode 1.148.0 src/vs/editor/common/diff/linesDiffComputer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::linesDiffComputer {

struct ILinesDiffComputer;
struct ILinesDiffComputerOptions;
class LinesDiff;
class MovedText;

// 对位 linesDiffComputer.ts :8 interface ILinesDiffComputer
struct ILinesDiffComputer
{
};

// 对位 linesDiffComputer.ts :12 interface ILinesDiffComputerOptions
struct ILinesDiffComputerOptions
{
    bool ignoreTrimWhitespace;
    double maxComputationTimeMs;
    bool computeMoves;
    std::optional<bool> extendToSubwords;
};

// 对位 linesDiffComputer.ts :19 class LinesDiff
class LinesDiff
{
public:
    std::any changes;
    std::any moves;
    std::any hitTimeout;
};

// 对位 linesDiffComputer.ts :38 class MovedText
class MovedText
{
public:
    std::any lineRangeMapping;
    std::vector<std::any> changes;
};

} // namespace nextpilot::plotscope::editor::linesDiffComputer
