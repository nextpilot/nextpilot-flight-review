// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/supports/richEditBrackets.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::supports_richEditBrackets {

struct InternalBracket;
class RichEditBracket;
class RichEditBrackets;
class BracketsUtils;

// 对位 supports/richEditBrackets.ts :11 interface InternalBracket
struct InternalBracket
{
    std::vector<QString> open;
    std::vector<QString> close;
};

// 对位 supports/richEditBrackets.ts :31 class RichEditBracket
class RichEditBracket
{
public:
    std::any richEditBracketBrand;
    QString languageId;
    double index;
    std::vector<QString> open;
    std::vector<QString> close;
    std::any forwardRegex;
    std::any reversedRegex;
    std::vector<QString> openSet;
    std::vector<QString> closeSet;
};

// 对位 supports/richEditBrackets.ts :185 class RichEditBrackets
class RichEditBrackets
{
public:
    std::any richEditBracketsBrand;
    std::vector<std::any> brackets;
    std::any forwardRegex;
    std::any reversedRegex;
    double maxBracketLength;
    std::any textIsBracket;
    std::any textIsOpenBracket;
};

// 对位 supports/richEditBrackets.ts :411 function createBracketOrRegExp
inline std::any createBracketOrRegExp() { return {}; }

// 对位 supports/richEditBrackets.ts :439 class BracketsUtils
class BracketsUtils
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::supports_richEditBrackets
