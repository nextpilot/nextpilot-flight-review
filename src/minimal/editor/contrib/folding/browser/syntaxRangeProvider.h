// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/folding/browser/syntaxRangeProvider.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::folding_browser_syntaxRangeProvider {

struct IFoldingRangeData;
class SyntaxRangeProvider;
class RangesCollector;

// 对位 folding/browser/syntaxRangeProvider.ts :14 interface IFoldingRangeData
struct IFoldingRangeData
{
    double rank;
};

// 对位 folding/browser/syntaxRangeProvider.ts :23 class SyntaxRangeProvider
class SyntaxRangeProvider
{
public:
    std::any disposables;
    std::any editorModel;
    std::any providers;
    std::function<void()> handleFoldingRangesChange;
    std::any foldingRangesLimit;
    std::any fallbackRangeProvider;
    std::vector<double> startIndexes;
    std::vector<double> endIndexes;
    std::vector<double> nestingLevels;
    std::vector<double> nestingLevelCounts;
    std::vector<std::any> types;
    double length;
};

// 对位 folding/browser/syntaxRangeProvider.ts :91 class RangesCollector
class RangesCollector
{
public:
    std::vector<double> startIndexes;
    std::vector<double> endIndexes;
    std::vector<double> nestingLevels;
    std::vector<double> nestingLevelCounts;
    std::vector<std::any> types;
    double length;
    std::any foldingRangesLimit;
};

// 对位 folding/browser/syntaxRangeProvider.ts :172 function sanitizeRanges
inline std::any sanitizeRanges() { return {}; }

} // namespace nextpilot::plotscope::editor::folding_browser_syntaxRangeProvider
