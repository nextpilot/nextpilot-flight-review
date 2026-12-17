// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/bracketPairsTextModelPart/bracketPairsTree/parser.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_parser {

class Parser;

// 对位 bracketPairsTextModelPart/bracketPairsTree/parser.ts :17 function parseDocument
inline std::any parseDocument() { return {}; }

// 对位 bracketPairsTextModelPart/bracketPairsTree/parser.ts :25 class Parser
class Parser
{
public:
    std::optional<std::any> oldNodeReader;
    std::any positionMapper;
    std::any itemsConstructed;
    std::any itemsFromCache;
    std::any tokenizer;
    std::any edits;
    std::any oldNode;
    std::any createImmutableLists;
    std::any openedBracketIds;
    std::any level;
};

} // namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_parser
