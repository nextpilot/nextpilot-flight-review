// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/treeSitter/treeSitterTree.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_treeSitter_treeSitterTree {

// 对位 tokens/treeSitter/treeSitterTree.ts :415 const enum TelemetryParseType
enum class TelemetryParseType
{
};

class TreeSitterTree;
struct TreeParseUpdateEvent;
struct RangeWithOffsets;
struct RangeChange;

// 对位 tokens/treeSitter/treeSitterTree.ts :19 class TreeSitterTree
class TreeSitterTree
{
public:
    std::any tree;
    std::any treeLastParsedVersion;
    std::any lastFullyParsed;
    std::any lastFullyParsedWithEdits;
    std::any onDidChangeContentQueue;
    std::any languageId;
    std::any ranges;
    std::any parser;
    std::any parserClass;
    std::any textModel;
    std::any startIndex;
    std::any oldEndIndex;
    std::any newEndIndex;
    std::any startPosition;
    std::any oldEndPosition;
    std::any newEndPosition;
    std::any endIndex;
    std::any endPosition;
    std::any newRange;
    std::any newRangeStartOffset;
    std::any newRangeEndOffset;
    std::any owner;
    std::any comment;
    std::any time;
    std::any passes;
    double versionId;
    std::any range;
    double startOffset;
    double endOffset;
};

// 对位 tokens/treeSitter/treeSitterTree.ts :420 interface TreeParseUpdateEvent
struct TreeParseUpdateEvent
{
    std::vector<std::any> ranges;
    double versionId;
};

// 对位 tokens/treeSitter/treeSitterTree.ts :425 interface RangeWithOffsets
struct RangeWithOffsets
{
    std::any range;
    double startOffset;
    double endOffset;
};

// 对位 tokens/treeSitter/treeSitterTree.ts :431 interface RangeChange
struct RangeChange
{
    std::any newRange;
    double newRangeStartOffset;
    double newRangeEndOffset;
};

// 对位 tokens/treeSitter/treeSitterTree.ts :448 function rangesEqual
inline std::any rangesEqual() { return {}; }

// 对位 tokens/treeSitter/treeSitterTree.ts :457 function rangesIntersect
inline std::any rangesIntersect() { return {}; }

} // namespace nextpilot::plotscope::editor::tokens_treeSitter_treeSitterTree
