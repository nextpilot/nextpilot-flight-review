// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/folding/browser/indentRangeProvider.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::folding_browser_indentRangeProvider {

class IndentRangeProvider;
class RangesCollector;
struct PreviousRegion;

// 对位 folding/browser/indentRangeProvider.ts :18 class IndentRangeProvider
class IndentRangeProvider
{
public:
    std::any editorModel;
    std::any languageConfigurationService;
    std::any foldingRangesLimit;
};

// 对位 folding/browser/indentRangeProvider.ts :38 class RangesCollector
class RangesCollector
{
public:
    std::vector<double> startIndexes;
    std::vector<double> endIndexes;
    std::vector<double> indentOccurrences;
    double length;
    std::any foldingRangesLimit;
    double indent;
    double endAbove;
    double line;
    std::any limit;
    std::function<void()> update;
};

// 对位 folding/browser/indentRangeProvider.ts :115 interface PreviousRegion
struct PreviousRegion
{
    double indent;
    double endAbove;
    double line;
    std::any limit;
    std::function<void()> update;
};

// 对位 folding/browser/indentRangeProvider.ts :126 function computeRanges
inline std::any computeRanges() { return {}; }

} // namespace nextpilot::plotscope::editor::folding_browser_indentRangeProvider
