// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_tokenizer {

// 对位 bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts :25 const enum TokenKind
enum class TokenKind
{
    Text = 0,
    OpeningBracket = 1,
    ClosingBracket = 2,
};

struct Tokenizer;
class Token;
struct ITokenizerSource;
class TextBufferTokenizer;
class NonPeekableTextBufferTokenizer;
class FastTokenizer;

// 对位 bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts :14 interface Tokenizer
struct Tokenizer
{
    std::any offset;
    std::any length;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts :31 type OpeningBracketId
using OpeningBracketId = double;

// 对位 bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts :33 class Token
class Token
{
public:
    std::any length;
    std::any kind;
    std::any bracketId;
    std::any bracketIds;
    std::any astNode;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts :53 interface ITokenizerSource
struct ITokenizerSource
{
    std::any tokenization;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts :63 class TextBufferTokenizer
class TextBufferTokenizer
{
public:
    double textBufferLineCount;
    double textBufferLastLineLength;
    std::any textModel;
    std::any bracketTokens;
    std::any offset;
    std::any peeked;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts :131 class NonPeekableTextBufferTokenizer
class NonPeekableTextBufferTokenizer
{
public:
    double textBufferLineCount;
    double textBufferLastLineLength;
    std::any line;
    std::any lineTokens;
    std::any peekedToken;
    std::any offset;
    std::vector<std::any> tokens;
    std::any length;
};

// 对位 bracketPairsTextModelPart/bracketPairsTree/tokenizer.ts :282 class FastTokenizer
class FastTokenizer
{
public:
    std::any offset;
    std::vector<std::any> tokens;
    std::any length;
};

} // namespace nextpilot::plotscope::editor::bracketPairsTextModelPart_bracketPairsTree_tokenizer
