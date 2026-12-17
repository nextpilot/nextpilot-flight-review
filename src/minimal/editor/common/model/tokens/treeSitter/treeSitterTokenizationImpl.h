// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/treeSitter/treeSitterTokenizationImpl.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_treeSitter_treeSitterTokenizationImpl {

class TreeSitterTokenizationImpl;
struct EndOffsetToken;
struct EndOffsetAndScopes;
struct EndOffsetWithMeta;

// 对位 tokens/treeSitter/treeSitterTokenizationImpl.ts :26 class TreeSitterTokenizationImpl
class TreeSitterTokenizationImpl
{
public:
    std::any tokenStore;
    double accurateVersion;
    double guessVersion;
    std::any onDidChangeTokens;
    std::any onDidCompleteBackgroundTokenization;
    std::any onDidChangeBackgroundTokenization;
    std::any encodedLanguageId;
    std::any tree;
    std::any highlightingQueries;
    std::any languageIdCodec;
    std::any visibleLineRanges;
    std::any owner;
    std::any changeTracker;
    std::any range;
    std::any startOffset;
    std::any endOffset;
    std::any newRange;
    std::any changes;
    std::any semanticTokensApplied;
    std::any ranges;
    std::any newRangeStartOffset;
    std::any newRangeEndOffset;
    std::any name;
    std::any text;
    std::any node;
    std::any startIndex;
    std::any endIndex;
    std::any startPosition;
    std::any lineNumber;
    std::any column;
    std::any endPosition;
    double metadata;
    std::vector<QString> scopes;
    std::optional<std::vector<double>> bracket;
};

// 对位 tokens/treeSitter/treeSitterTokenizationImpl.ts :793 interface EndOffsetToken
struct EndOffsetToken
{
    double endOffset;
    double metadata;
};

// 对位 tokens/treeSitter/treeSitterTokenizationImpl.ts :798 interface EndOffsetAndScopes
struct EndOffsetAndScopes
{
    double endOffset;
    std::vector<QString> scopes;
    std::optional<std::vector<double>> bracket;
    std::any encodedLanguageId;
};

// 对位 tokens/treeSitter/treeSitterTokenizationImpl.ts :805 interface EndOffsetWithMeta
struct EndOffsetWithMeta
{
    std::optional<double> metadata;
};

// 对位 tokens/treeSitter/treeSitterTokenizationImpl.ts :808 const TREESITTER_BASE_SCOPES
inline const struct
{ // const 对象 TREESITTER_BASE_SCOPES
} TREESITTER_BASE_SCOPES{};

} // namespace nextpilot::plotscope::editor::tokens_treeSitter_treeSitterTokenizationImpl
