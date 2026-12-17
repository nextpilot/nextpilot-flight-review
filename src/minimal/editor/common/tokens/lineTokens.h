// 本文件对位 VSCode 1.148.0 src/vs/editor/common/tokens/lineTokens.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::tokens_lineTokens {

struct IViewLineTokens;
class LineTokens;
class SliceLineTokens;
class TokenArray;
class TokenInfo;
class TokenArrayBuilder;

// 对位 tokens/lineTokens.ts :14 interface IViewLineTokens
struct IViewLineTokens
{
    std::any languageIdCodec;
};

// 对位 tokens/lineTokens.ts :32 class LineTokens
class LineTokens
{
public:
    std::any lineTokensBrand;
    std::any tokens;
    double tokensCount;
    QString text;
    std::any languageIdCodec;
    std::any source;
    double startOffset;
    double endOffset;
    double deltaOffset;
    double firstTokenIndex;
    std::vector<std::any> tokenInfo;
    std::any length;
    std::any metadata;
};

// 对位 tokens/lineTokens.ts :305 class SliceLineTokens
class SliceLineTokens
{
public:
    std::any source;
    double startOffset;
    double endOffset;
    double deltaOffset;
    double firstTokenIndex;
    double tokensCount;
    std::any languageIdCodec;
};

// 对位 tokens/lineTokens.ts :413 function getStandardTokenTypeAtPosition
inline std::any getStandardTokenTypeAtPosition() { return {}; }

// 对位 tokens/lineTokens.ts :435 class TokenArray
class TokenArray
{
public:
    std::vector<std::any> tokenInfo;
};

// 对位 tokens/lineTokens.ts :504 type ITokenMetadata
using ITokenMetadata = double;

// 对位 tokens/lineTokens.ts :506 class TokenInfo
class TokenInfo
{
public:
    std::any length;
    std::any metadata;
};

// 对位 tokens/lineTokens.ts :516 class TokenArrayBuilder
class TokenArrayBuilder
{
public:
    std::vector<std::any> tokens;
};

} // namespace nextpilot::plotscope::editor::tokens_lineTokens
