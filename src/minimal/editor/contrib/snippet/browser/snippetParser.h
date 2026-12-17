// 本文件对位 VSCode 1.148.0 src/vs/editor/contrib/snippet/browser/snippetParser.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::snippet_browser_snippetParser {

// 对位 snippet/browser/snippetParser.ts :8 const enum TokenType
enum class TokenType
{
    Dollar = 0,
    Colon = 1,
    Comma = 2,
    CurlyOpen = 3,
    CurlyClose = 4,
    Backslash = 5,
    Forwardslash = 6,
    Pipe = 7,
    Int = 8,
    VariableName = 9,
    Format = 10,
    Plus = 11,
    Dash = 12,
    QuestionMark = 13,
    EOF_ = 14, // 对位 TS 枚举 EOF（规避 C stdio 宏）
};

struct Token;
class Scanner;
class Marker;
class Text;
class TransformableMarker;
class Placeholder;
class Choice;
class Transform;
class FormatString;
class Variable;
struct VariableResolver;
class TextmateSnippet;
class SnippetParser;

// 对位 snippet/browser/snippetParser.ts :26 interface Token
struct Token
{
    std::any type;
    double pos;
    double len;
};

// 对位 snippet/browser/snippetParser.ts :33 class Scanner
class Scanner
{
public:
    std::any value;
    std::any pos;
    std::any markerBrand;
    std::vector<std::any> children;
    std::optional<std::any> transform;
    std::vector<std::any> options;
    std::any regexp;
    std::any index;
    std::optional<std::any> shorthandName;
    std::optional<std::any> ifValue;
    std::optional<std::any> elseValue;
    std::optional<std::any> placeholders;
    std::any scanner;
    std::any token;
};

// 对位 snippet/browser/snippetParser.ts :130 class Marker
class Marker
{
public:
    std::any markerBrand;
    std::vector<std::any> children;
    std::optional<std::any> transform;
    std::vector<std::any> options;
    std::any regexp;
    std::any index;
    std::optional<std::any> shorthandName;
    std::optional<std::any> ifValue;
    std::optional<std::any> elseValue;
    std::optional<std::any> placeholders;
    std::any scanner;
    std::any token;
};

// 对位 snippet/browser/snippetParser.ts :201 class Text
class Text
{
public:
    // 行为由对位基准承载
};

// 对位 snippet/browser/snippetParser.ts :224 class TransformableMarker
class TransformableMarker
{
public:
    std::optional<std::any> transform;
};

// 对位 snippet/browser/snippetParser.ts :228 class Placeholder
class Placeholder
{
public:
    // 行为由对位基准承载
};

// 对位 snippet/browser/snippetParser.ts :285 class Choice
class Choice
{
public:
    std::vector<std::any> options;
};

// 对位 snippet/browser/snippetParser.ts :318 class Transform
class Transform
{
public:
    std::any regexp;
    std::any index;
    std::optional<std::any> shorthandName;
    std::optional<std::any> ifValue;
    std::optional<std::any> elseValue;
    std::optional<std::any> placeholders;
    std::any scanner;
    std::any token;
};

// 对位 snippet/browser/snippetParser.ts :368 class FormatString
class FormatString
{
public:
    std::any index;
    std::optional<std::any> shorthandName;
    std::optional<std::any> ifValue;
    std::optional<std::any> elseValue;
    std::optional<std::any> placeholders;
    std::any scanner;
    std::any token;
};

// 对位 snippet/browser/snippetParser.ts :490 class Variable
class Variable
{
public:
    // 行为由对位基准承载
};

// 对位 snippet/browser/snippetParser.ts :530 interface VariableResolver
struct VariableResolver
{
};

// 对位 snippet/browser/snippetParser.ts :546 class TextmateSnippet
class TextmateSnippet
{
public:
    std::optional<std::any> placeholders;
    std::any scanner;
    std::any token;
};

// 对位 snippet/browser/snippetParser.ts :648 class SnippetParser
class SnippetParser
{
public:
    // 行为由对位基准承载
};

} // namespace nextpilot::plotscope::editor::snippet_browser_snippetParser
