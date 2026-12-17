// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/supports/characterPair.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::supports_characterPair {

class CharacterPairSupport;

// 对位 supports/characterPair.ts :8 class CharacterPairSupport
class CharacterPairSupport
{
public:
    std::vector<std::any> autoClosingPairs;
    std::vector<std::any> surroundingPairs;
    QString autoCloseBeforeForQuotes;
    QString autoCloseBeforeForBrackets;
};

} // namespace nextpilot::plotscope::editor::supports_characterPair
