// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/supports/electricCharacter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::supports_electricCharacter {

struct IElectricAction;
class BracketElectricCharacterSupport;

// 对位 supports/electricCharacter.ts :14 interface IElectricAction
struct IElectricAction
{
    QString matchOpenBracket;
    std::any richEditBrackets;
};

// 对位 supports/electricCharacter.ts :20 class BracketElectricCharacterSupport
class BracketElectricCharacterSupport
{
public:
    std::any richEditBrackets;
    std::any matchOpenBracket;
};

} // namespace nextpilot::plotscope::editor::supports_electricCharacter
