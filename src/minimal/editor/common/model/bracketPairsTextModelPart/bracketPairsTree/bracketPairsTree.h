// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/bracketPairsTextModelPart/bracketPairsTree/bracketPairsTree.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_bracketPairsTree {

class BracketPairsTree;
class CollectBracketPairsContext;

// 对位 bracketPairsTextModelPart/bracketPairsTree/bracketPairsTree.ts :27 class BracketPairsTree
class BracketPairsTree
{
public:
    std::any initialAstWithoutTokens;
    std::any astWithTokens;
    std::vector<std::any> queuedTextEditsForInitialAstWithoutTokens;
    std::vector<std::any> queuedTextEdits;
    std::any textModel;
    std::function<void()> getLanguageConfiguration;
    std::any bracketInfo;
    std::any node;
    std::any nodeOffsetStart;
    std::any nodeOffsetEnd;
    std::any startOffset;
    std::any endOffset;
    std::function<void()> push;
    std::any level;
    std::any nestingLevelOfEqualBracketType;
    std::any levelPerBracketType;
    std::any onlyColorizedBrackets;
    std::any parentPairIsIncomplete;
    std::any includeMinIndentation;
    std::any context;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/bracketPairsTree.ts :422 class CollectBracketPairsContext
class CollectBracketPairsContext
{
public:
    std::function<void()> push;
    std::any includeMinIndentation;
    std::any textModel;
};

} // namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_bracketPairsTree
