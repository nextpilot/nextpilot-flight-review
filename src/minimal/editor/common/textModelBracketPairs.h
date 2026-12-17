// 本文件对位 VSCode 1.148.0 src/vs/editor/common/textModelBracketPairs.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModelBracketPairs {

struct IBracketPairsTextModelPart;
struct IFoundBracket;
class BracketInfo;
class BracketPairInfo;
class BracketPairWithMinIndentationInfo;

// 对位 textModelBracketPairs.ts :13 interface IBracketPairsTextModelPart
struct IBracketPairsTextModelPart
{
    std::any onDidChange;
};

// 对位 textModelBracketPairs.ts :75 interface IFoundBracket
struct IFoundBracket
{
    std::any range;
    std::any bracketInfo;
};

// 对位 textModelBracketPairs.ts :80 class BracketInfo
class BracketInfo
{
public:
    std::any range;
    std::any nestingLevel;
    std::any nestingLevelOfEqualBracketType;
    std::any isInvalid;
};

// 对位 textModelBracketPairs.ts :90 class BracketPairInfo
class BracketPairInfo
{
public:
    std::any range;
    std::any openingBracketRange;
    std::any closingBracketRange;
    std::any nestingLevel;
    std::any nestingLevelOfEqualBracketType;
    std::any bracketPairNode;
};

// 对位 textModelBracketPairs.ts :112 class BracketPairWithMinIndentationInfo
class BracketPairWithMinIndentationInfo
{
public:
    std::any range;
    std::any openingBracketRange;
    std::any closingBracketRange;
    std::any nestingLevel;
    std::any nestingLevelOfEqualBracketType;
    std::any bracketPairNode;
    std::any minVisibleColumnIndentation;
};

} // namespace nextpilot::plotscope::editor::textModelBracketPairs
