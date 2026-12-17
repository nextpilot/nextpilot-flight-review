// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/tokens/treeSitter/treeSitterSyntaxTokenBackend.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_treeSitter_treeSitterSyntaxTokenBackend {

class TreeSitterSyntaxTokenBackend;

// 对位 tokens/treeSitter/treeSitterSyntaxTokenBackend.ts :22 class TreeSitterSyntaxTokenBackend
class TreeSitterSyntaxTokenBackend
{
public:
    std::any backgroundTokenizationState;
    std::any onDidChangeBackgroundTokenizationState;
    std::any tree;
    std::any tokenizationImpl;
    std::any languageIdObs;
    std::any languageIdCodec;
    std::any textModel;
    std::any visibleLineRanges;
    std::any semanticTokensApplied;
    std::any ranges;
    std::any fromLineNumber;
    std::any toLineNumber;
};

} // namespace nextpilot::plotscope::editor::tokens_treeSitter_treeSitterSyntaxTokenBackend
