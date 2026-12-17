// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/folding/browser/foldingRanges.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::folding_browser_foldingRanges {

// 对位 folding/browser/foldingRanges.ts :13 const enum FoldSource
enum class FoldSource
{
    provider = 0,
    userDefined = 1,
    recovered = 2,
};

struct ILineRange;
struct FoldRange;
class BitField;
class FoldingRegions;
class FoldingRegion;

// 对位 folding/browser/foldingRanges.ts :8 interface ILineRange
struct ILineRange
{
    double startLineNumber;
    double endLineNumber;
};

// 对位 folding/browser/foldingRanges.ts :19 const foldSourceAbbr
inline const struct
{ // const 对象 foldSourceAbbr
} foldSourceAbbr{};

// 对位 folding/browser/foldingRanges.ts :25 interface FoldRange
struct FoldRange
{
    double startLineNumber;
    double endLineNumber;
    std::any type;
    bool isCollapsed;
    std::any source;
};

// 对位 folding/browser/foldingRanges.ts :33 const MAX_FOLDING_REGIONS
inline const std::any MAX_FOLDING_REGIONS{};

// 对位 folding/browser/foldingRanges.ts :34 const MAX_LINE_NUMBER
inline const std::any MAX_LINE_NUMBER{};

// 对位 folding/browser/foldingRanges.ts :38 class BitField
class BitField
{
public:
    std::any states;
};

// 对位 folding/browser/foldingRanges.ts :63 class FoldingRegions
class FoldingRegions
{
public:
    std::any startIndexes;
    std::any endIndexes;
    std::any collapseStates;
    std::any userDefinedStates;
    std::any recoveredStates;
    bool parentsComputed;
    std::any types;
    std::any startLineNumber;
    std::any endLineNumber;
    std::any type;
    std::any isCollapsed;
    std::any source;
    std::any rangesA;
    std::any rangesB;
    std::any maxLineNumber;
    std::optional<std::any> selection;
};

// 对位 folding/browser/foldingRanges.ts :395 class FoldingRegion
class FoldingRegion
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::folding_browser_foldingRanges
