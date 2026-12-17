// 本文件对位 VSCode 1.148.0 src/vs/editor/common/tokens/sparseMultilineTokens.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_sparseMultilineTokens {

class SparseMultilineTokens;
class SparseMultilineTokensStorage;
class SparseLineTokens;

// 对位 tokens/sparseMultilineTokens.ts :16 class SparseMultilineTokens
class SparseMultilineTokens
{
public:
    double startLineNumber;
    double endLineNumber;
    std::any tokens;
    double tokenCount;
};

// 对位 tokens/sparseMultilineTokens.ts :173 class SparseMultilineTokensStorage
class SparseMultilineTokensStorage
{
public:
    std::any tokens;
    double tokenCount;
};

// 对位 tokens/sparseMultilineTokens.ts :594 class SparseLineTokens
class SparseLineTokens
{
public:
    std::any tokens;
};

} // namespace nextpilot::plotscope::editor::tokens_sparseMultilineTokens
