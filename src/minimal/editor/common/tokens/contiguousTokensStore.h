// 本文件对位 VSCode 1.148.0 src/vs/editor/common/tokens/contiguousTokensStore.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_contiguousTokensStore {

class ContiguousTokensStore;

// 对位 tokens/contiguousTokensStore.ts :19 class ContiguousTokensStore
class ContiguousTokensStore
{
public:
    std::vector<std::any> lineTokens;
    double len;
    std::any languageIdCodec;
};

} // namespace nextpilot::plotscope::editor::tokens_contiguousTokensStore
