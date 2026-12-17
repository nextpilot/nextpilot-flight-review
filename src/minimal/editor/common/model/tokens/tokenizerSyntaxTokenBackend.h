// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/tokenizerSyntaxTokenBackend.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_tokenizerSyntaxTokenBackend {

class TokenizerSyntaxTokenBackend;

// 对位 tokens/tokenizerSyntaxTokenBackend.ts :26 class TokenizerSyntaxTokenBackend
class TokenizerSyntaxTokenBackend
{
public:
    std::any tokenizer;
    std::any backgroundTokenizationState;
    std::any onDidChangeBackgroundTokenizationState;
    std::any defaultBackgroundTokenizer;
    std::any debugBackgroundTokens;
    std::any debugBackgroundStates;
    std::any languageIdCodec;
    std::any textModel;
    std::function<void()> getLanguageId;
    std::any attachedViews;
    std::any semanticTokensApplied;
    std::any ranges;
    std::any fromLineNumber;
    std::any toLineNumber;
    std::function<void()> setTokens;
    std::function<void()> setFontInfo;
    std::function<void()> backgroundTokenizationFinished;
    std::function<void()> setEndState;
};

} // namespace nextpilot::plotscope::editor::tokens_tokenizerSyntaxTokenBackend
