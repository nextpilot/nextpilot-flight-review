// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/tokenizationTextModelPart.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_tokenizationTextModelPart {

class TokenizationTextModelPart;

// 对位 tokens/tokenizationTextModelPart.ts :31 class TokenizationTextModelPart
class TokenizationTextModelPart
{
public:
    std::any semanticTokens;
    std::any onDidChangeLanguage;
    std::any onDidChangeLanguageConfiguration;
    std::any onDidChangeTokens;
    std::any onDidChangeFontTokens;
    std::any tokens;
    std::any useTreeSitter;
    std::any languageIdObs;
    std::any textModel;
    std::any bracketPairsTextModelPart;
    std::any languageId;
    std::any attachedViews;
    std::any semanticTokensApplied;
    std::any ranges;
    std::any fromLineNumber;
    std::any toLineNumber;
    std::any word;
    std::any startColumn;
    std::any endColumn;
    std::any oldLanguage;
    std::any newLanguage;
};

} // namespace nextpilot::plotscope::editor::tokens_tokenizationTextModelPart
