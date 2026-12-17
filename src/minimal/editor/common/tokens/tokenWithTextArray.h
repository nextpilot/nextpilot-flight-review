// 本文件对位 VSCode 1.148.0 src/vs/editor/common/tokens/tokenWithTextArray.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_tokenWithTextArray {

class TokenWithTextArray;
class TokenWithTextInfo;
class TokenWithTextArrayBuilder;

// 对位 tokens/tokenWithTextArray.ts :18 class TokenWithTextArray
class TokenWithTextArray
{
public:
    std::any tokenInfo;
};

// 对位 tokens/tokenWithTextArray.ts :87 type TokenMetadata
using TokenMetadata = double;

// 对位 tokens/tokenWithTextArray.ts :89 class TokenWithTextInfo
class TokenWithTextInfo
{
public:
    std::any text;
    std::any metadata;
};

// 对位 tokens/tokenWithTextArray.ts :99 class TokenWithTextArrayBuilder
class TokenWithTextArrayBuilder
{
public:
    std::vector<std::any> tokens;
};

} // namespace nextpilot::plotscope::editor::tokens_tokenWithTextArray
