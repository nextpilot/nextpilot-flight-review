// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/semanticTokens/common/getSemanticTokens.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::semanticTokens_common_getSemanticTokens {

class DocumentSemanticTokensResult;
class DocumentRangeSemanticTokensResult;

// 对位 semanticTokens/common/getSemanticTokens.ts :20 function isSemanticTokens
inline std::any isSemanticTokens() { return {}; }

// 对位 semanticTokens/common/getSemanticTokens.ts :24 function isSemanticTokensEdits
inline std::any isSemanticTokensEdits() { return {}; }

// 对位 semanticTokens/common/getSemanticTokens.ts :28 class DocumentSemanticTokensResult
class DocumentSemanticTokensResult
{
public:
    std::any provider;
    std::any tokens;
    std::any error;
};

// 对位 semanticTokens/common/getSemanticTokens.ts :36 function hasDocumentSemanticTokensProvider
inline std::any hasDocumentSemanticTokensProvider() { return {}; }

// 对位 semanticTokens/common/getSemanticTokens.ts :90 class DocumentRangeSemanticTokensResult
class DocumentRangeSemanticTokensResult
{
public:
    std::any provider;
    std::any tokens;
};

// 对位 semanticTokens/common/getSemanticTokens.ts :97 function hasDocumentRangeSemanticTokensProvider
inline std::any hasDocumentRangeSemanticTokensProvider() { return {}; }

} // namespace nextpilot::plotscope::editor::semanticTokens_common_getSemanticTokens
