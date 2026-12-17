// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/bracketPairsTextModelPart/bracketPairsTree/brackets.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_brackets {

class BracketTokens;
class LanguageAgnosticBracketTokens;

// 对位 bracketPairsTextModelPart/bracketPairsTree/brackets.ts :13 class BracketTokens
class BracketTokens
{
public:
    std::any regExpGlobal;
    std::any map;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/brackets.ts :113 class LanguageAgnosticBracketTokens
class LanguageAgnosticBracketTokens
{
public:
    std::any denseKeyProvider;
    std::function<void()> getLanguageConfiguration;
};

} // namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_brackets
