// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/semanticTokens/browser/documentSemanticTokens.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::semanticTokens_browser_documentSemanticTokens {

class DocumentSemanticTokensFeature;
class ModelSemanticColoring;
class SemanticTokensResponse;

// 对位 semanticTokens/browser/documentSemanticTokens.ts :27 class DocumentSemanticTokensFeature
class DocumentSemanticTokensFeature
{
public:
    bool isDisposed;
    std::any model;
    std::any provider;
    std::any debounceInformation;
    std::any fetchDocumentSemanticTokens;
    std::any currentDocumentResponse;
    std::any currentDocumentRequestCancellationTokenSource;
    bool providersChangedDuringRequest;
    std::any resultId;
    std::any data;
};

// 对位 semanticTokens/browser/documentSemanticTokens.ts :129 class ModelSemanticColoring
class ModelSemanticColoring
{
public:
    bool isDisposed;
    std::any model;
    std::any provider;
    std::any debounceInformation;
    std::any fetchDocumentSemanticTokens;
    std::any currentDocumentResponse;
    std::any currentDocumentRequestCancellationTokenSource;
    bool providersChangedDuringRequest;
    std::any resultId;
    std::any data;
};

// 对位 semanticTokens/browser/documentSemanticTokens.ts :434 class SemanticTokensResponse
class SemanticTokensResponse
{
public:
    std::any provider;
    std::any resultId;
    std::any data;
};

} // namespace nextpilot::plotscope::editor::semanticTokens_browser_documentSemanticTokens
