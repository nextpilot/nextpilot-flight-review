#pragma once

// 对位 VSCode `src/vs/base/common/json.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`ScanError`（:6）、`SyntaxKind`（:16）、`JSONScanner`（:39）、`ParseError`（:76）、
// `ParseErrorCode`（:82）、`NodeType`（:101）、`Node`（:103）、`Segment`/`JSONPath`（:113）、
// `Location`（:116）、`ParseOptions`（:138/144）、`JSONVisitor`（:150）、`createScanner`（:201）、
// `isWhitespace`（:561）、`isLineBreak`（:567）、`isDigit`（:571）、`CharacterCodes`（:575）、
// `NodeImpl`（:712）、`getLocation`（:725）、`setObjectProperty`（:847）、`parse`（:864）、
// `parseTree`（:914）、`findNodeAtLocation`（:979）、`getNodePath`（:1014）、`getNodeValue`（:1034）、
// `contains`（:1059）、`findNodeAtOffset`（:1066）、`visit`（:1087）、`getNodeType`（:1329）。
//
// 承载差异（如实标注）：
//   - 基准 `any` / `unknown` 落 `QVariant`；JSON 对象 `Record<string, unknown>` 落 `QVariantMap`、
//     数组落 `QVariantList`（与 marshalling.h 已登记的 `unknown` → `QVariant` 同一承载）。
//   - 基准 `type NodeType = 'object' | ...` 是字面量联合，落 `enum class NodeType`，取值一一对应。
//   - 基准 `type Segment = string | number` 落 `std::variant<QString, int>`；`JSONPath = Segment[]`
//     落 `std::vector<Segment>`。
//   - 基准 `createScanner` 返回对象字面量（结构上满足 `JSONScanner`），C++ 需一个实现类型：该类型
//     定义在 `createScanner` 函数体内（局部类，不是模块级自造名词），对外只暴露 `JSONScanner`。
//   - 基准 `Node.parent` 是弱引用（`delete result.parent` 手动摘除），C++ 落裸指针 + 子节点由
//     `std::unique_ptr` 持有；`parseTree` 返回 `std::unique_ptr<Node>`（基准返回裸 Node）。
//   - 基准 `ParseOptions` 命名空间里的 `DEFAULT` 落 `ParseOptions::DEFAULT` 静态常量成员
//     （C++ 不能给结构体开同名命名空间）。
//   - 基准 `Location.matches` 是闭包，落 `std::function<bool(const JSONPath &)>`。
//   - 基准 `visit` 返回 `any`，实际只返回 `true`/`false`，落 `bool`。
//   - 基准 `NodeImpl` 是 `Node` 的字段收窄版本；C++ 的 `Node` 已按可写字段承载（`parseTree` 要就地
//     改 `length`/`parent`/`colonOffset`），故不再单列 `NodeImpl`。
//   - 基准 `throw earlyReturnException` 用哨兵对象跳出 visitor，C++ 落 `EarlyReturn` 局部异常类型
//     （同样只在本函数内定义，不外泄）。

#include <QChar>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include <algorithm>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

// 基准 `SyntaxKind.EOF` 与 C 运行库的 `EOF` 宏（stdio.h，值为 -1）同名；此处取消宏，保住基准名。
#ifdef EOF
#undef EOF
#endif

namespace nextpilot::plotscope::base {

// json.ts:6 `export const enum ScanError`
enum class ScanError
{
    None = 0,
    UnexpectedEndOfComment = 1,
    UnexpectedEndOfString = 2,
    UnexpectedEndOfNumber = 3,
    InvalidUnicode = 4,
    InvalidEscapeCharacter = 5,
    InvalidCharacter = 6
};

// json.ts:16 `export const enum SyntaxKind`
enum class SyntaxKind
{
    OpenBraceToken = 1,
    CloseBraceToken = 2,
    OpenBracketToken = 3,
    CloseBracketToken = 4,
    CommaToken = 5,
    ColonToken = 6,
    NullKeyword = 7,
    TrueKeyword = 8,
    FalseKeyword = 9,
    StringLiteral = 10,
    NumericLiteral = 11,
    LineCommentTrivia = 12,
    BlockCommentTrivia = 13,
    LineBreakTrivia = 14,
    Trivia = 15,
    Unknown = 16,
    EOF = 17
};

// json.ts:39 `export interface JSONScanner`
class JSONScanner
{
public:
    virtual ~JSONScanner() = default;

    // Sets the scan position to a new offset. A call to 'scan' is needed to get the first token.
    virtual void setPosition(int pos) = 0;
    // Read the next token. Returns the token code.
    virtual SyntaxKind scan() = 0;
    // Returns the current scan position, which is after the last read token.
    virtual int getPosition() const = 0;
    // Returns the last read token.
    virtual SyntaxKind getToken() const = 0;
    // Returns the last read token value.
    virtual QString getTokenValue() const = 0;
    // The start offset of the last read token.
    virtual int getTokenOffset() const = 0;
    // The length of the last read token.
    virtual int getTokenLength() const = 0;
    // An error code of the last scan.
    virtual ScanError getTokenError() const = 0;
};

// json.ts:82 `export const enum ParseErrorCode`（前置声明，`ParseError` 已用到该类型）
enum class ParseErrorCode : int;

// json.ts:76 `export interface ParseError`
struct ParseError
{
    ParseErrorCode error = static_cast<ParseErrorCode>(0);
    int offset = 0;
    int length = 0;
};

// json.ts:82 `export const enum ParseErrorCode`
enum class ParseErrorCode : int
{
    InvalidSymbol = 1,
    InvalidNumberFormat = 2,
    PropertyNameExpected = 3,
    ValueExpected = 4,
    ColonExpected = 5,
    CommaExpected = 6,
    CloseBraceExpected = 7,
    CloseBracketExpected = 8,
    EndOfFileExpected = 9,
    InvalidCommentToken = 10,
    UnexpectedEndOfComment = 11,
    UnexpectedEndOfString = 12,
    UnexpectedEndOfNumber = 13,
    InvalidUnicode = 14,
    InvalidEscapeCharacter = 15,
    InvalidCharacter = 16
};

// json.ts:101 `export type NodeType`
enum class NodeType
{
    Object,
    Array,
    Property,
    String,
    Number,
    Boolean,
    Null
};

// json.ts:103 `export interface Node`
struct Node
{
    NodeType type = NodeType::Null;
    std::optional<QVariant> value;
    int offset = 0;
    int length = 0;
    std::optional<int> colonOffset;
    Node *parent = nullptr;
    std::vector<std::unique_ptr<Node>> children;
};

// json.ts:113 `export type Segment = string | number`
using Segment = std::variant<QString, int>;
// `export type JSONPath = Segment[]`
using JSONPath = std::vector<Segment>;

// json.ts:116 `export interface Location`
struct Location
{
    // The previous property key or literal value (string, number, boolean or null) or undefined.
    // 承载：基准靠 GC 保住 `previousNodeInst`，C++ 用 `shared_ptr` 同样保活（空表示 undefined）。
    std::shared_ptr<Node> previousNode;
    // The path describing the location in the JSON document.
    JSONPath path;
    // Matches the locations path against a pattern consisting of strings and numbers.
    // '*' matches a single segment, '**' matches a sequence of segments or no segment.
    std::function<bool(const JSONPath &)> matches;
    // If set, the location's offset is at a property key.
    bool isAtPropertyKey = false;
};

// json.ts:138 `export interface ParseOptions` + `export namespace ParseOptions { export const DEFAULT }`
struct ParseOptions
{
    std::optional<bool> disallowComments;
    std::optional<bool> allowTrailingComma;
    std::optional<bool> allowEmptyContent;

    // json.ts:145 基准 `DEFAULT = { allowTrailingComma: true }`（C++ 落静态成员，见文件头）
    static const ParseOptions &DEFAULT()
    {
        static const ParseOptions value = [] {
            ParseOptions options;
            options.allowTrailingComma = true;
            return options;
        }();
        return value;
    }
};

// json.ts:150 `export interface JSONVisitor`
struct JSONVisitor
{
    std::optional<std::function<void(int offset, int length)>> onObjectBegin;
    std::optional<std::function<void(const QString &property, int offset, int length)>> onObjectProperty;
    std::optional<std::function<void(int offset, int length)>> onObjectEnd;
    std::optional<std::function<void(int offset, int length)>> onArrayBegin;
    std::optional<std::function<void(int offset, int length)>> onArrayEnd;
    std::optional<std::function<void(const QVariant &value, int offset, int length)>> onLiteralValue;
    std::optional<std::function<void(const QString &character, int offset, int length)>> onSeparator;
    std::optional<std::function<void(int offset, int length)>> onComment;
    std::optional<std::function<void(ParseErrorCode error, int offset, int length)>> onError;
};

// json.ts:575 `const enum CharacterCodes`
enum class CharacterCodes
{
    nullCharacter = 0,
    maxAsciiCharacter = 0x7F,

    lineFeed = 0x0A,
    carriageReturn = 0x0D,
    lineSeparator = 0x2028,
    paragraphSeparator = 0x2029,

    nextLine = 0x0085,

    space = 0x0020,
    nonBreakingSpace = 0x00A0,
    enQuad = 0x2000,
    emQuad = 0x2001,
    enSpace = 0x2002,
    emSpace = 0x2003,
    threePerEmSpace = 0x2004,
    fourPerEmSpace = 0x2005,
    sixPerEmSpace = 0x2006,
    figureSpace = 0x2007,
    punctuationSpace = 0x2008,
    thinSpace = 0x2009,
    hairSpace = 0x200A,
    zeroWidthSpace = 0x200B,
    narrowNoBreakSpace = 0x202F,
    ideographicSpace = 0x3000,
    mathematicalSpace = 0x205F,
    ogham = 0x1680,

    underscore = 0x5F,
    dollar = 0x24,

    _0 = 0x30,
    _1 = 0x31,
    _2 = 0x32,
    _3 = 0x33,
    _4 = 0x34,
    _5 = 0x35,
    _6 = 0x36,
    _7 = 0x37,
    _8 = 0x38,
    _9 = 0x39,

    a = 0x61,
    b = 0x62,
    c = 0x63,
    d = 0x64,
    e = 0x65,
    f = 0x66,
    g = 0x67,
    h = 0x68,
    i = 0x69,
    j = 0x6A,
    k = 0x6B,
    l = 0x6C,
    m = 0x6D,
    n = 0x6E,
    o = 0x6F,
    p = 0x70,
    q = 0x71,
    r = 0x72,
    s = 0x73,
    t = 0x74,
    u = 0x75,
    v = 0x76,
    w = 0x77,
    x = 0x78,
    y = 0x79,
    z = 0x7A,

    A = 0x41,
    B = 0x42,
    C = 0x43,
    D = 0x44,
    E = 0x45,
    F = 0x46,
    G = 0x47,
    H = 0x48,
    I = 0x49,
    J = 0x4A,
    K = 0x4B,
    L = 0x4C,
    M = 0x4D,
    N = 0x4E,
    O = 0x4F,
    P = 0x50,
    Q = 0x51,
    R = 0x52,
    S = 0x53,
    T = 0x54,
    U = 0x55,
    V = 0x56,
    W = 0x57,
    X = 0x58,
    Y = 0x59,
    Z = 0x5A,

    ampersand = 0x26,
    asterisk = 0x2A,
    at = 0x40,
    backslash = 0x5C,
    bar = 0x7C,
    caret = 0x5E,
    closeBrace = 0x7D,
    closeBracket = 0x5D,
    closeParen = 0x29,
    colon = 0x3A,
    comma = 0x2C,
    dot = 0x2E,
    doubleQuote = 0x22,
    equals = 0x3D,
    exclamation = 0x21,
    greaterThan = 0x3E,
    lessThan = 0x3C,
    minus = 0x2D,
    openBrace = 0x7B,
    openBracket = 0x5B,
    openParen = 0x28,
    percent = 0x25,
    plus = 0x2B,
    question = 0x3F,
    semicolon = 0x3B,
    singleQuote = 0x27,
    slash = 0x2F,
    tilde = 0x7E,

    backspace = 0x08,
    formFeed = 0x0C,
    byteOrderMark = 0xFEFF,
    tab = 0x09,
    verticalTab = 0x0B
};

// json.ts:561 `function isWhitespace(ch: number): boolean`
inline bool isWhitespace(unsigned int ch)
{
    return ch == static_cast<unsigned int>(CharacterCodes::space) ||
           ch == static_cast<unsigned int>(CharacterCodes::tab) ||
           ch == static_cast<unsigned int>(CharacterCodes::verticalTab) ||
           ch == static_cast<unsigned int>(CharacterCodes::formFeed) ||
           ch == static_cast<unsigned int>(CharacterCodes::nonBreakingSpace) ||
           ch == static_cast<unsigned int>(CharacterCodes::ogham) ||
           (ch >= static_cast<unsigned int>(CharacterCodes::enQuad) &&
            ch <= static_cast<unsigned int>(CharacterCodes::zeroWidthSpace)) ||
           ch == static_cast<unsigned int>(CharacterCodes::narrowNoBreakSpace) ||
           ch == static_cast<unsigned int>(CharacterCodes::mathematicalSpace) ||
           ch == static_cast<unsigned int>(CharacterCodes::ideographicSpace) ||
           ch == static_cast<unsigned int>(CharacterCodes::byteOrderMark);
}

// json.ts:567 `function isLineBreak(ch: number): boolean`
inline bool isLineBreak(unsigned int ch)
{
    return ch == static_cast<unsigned int>(CharacterCodes::lineFeed) ||
           ch == static_cast<unsigned int>(CharacterCodes::carriageReturn) ||
           ch == static_cast<unsigned int>(CharacterCodes::lineSeparator) ||
           ch == static_cast<unsigned int>(CharacterCodes::paragraphSeparator);
}

// json.ts:571 `function isDigit(ch: number): boolean`
inline bool isDigit(unsigned int ch)
{
    return ch >= static_cast<unsigned int>(CharacterCodes::_0) && ch <= static_cast<unsigned int>(CharacterCodes::_9);
}

// json.ts:201 `export function createScanner(text: string, ignoreTrivia: boolean = false): JSONScanner`
inline std::shared_ptr<JSONScanner> createScanner(const QString &text, bool ignoreTrivia = false)
{
    // 基准返回对象字面量；C++ 用本函数内的局部类型承载，对外只见 `JSONScanner`（见文件头）。
    class Scanner final : public JSONScanner
    {
    public:
        Scanner(const QString &source, bool skipTrivia) : text(source), len(source.length()), ignoreTrivia(skipTrivia)
        {
        }

        void setPosition(int newPosition) override
        {
            pos = newPosition;
            value = QStringLiteral("");
            tokenOffset = 0;
            token = SyntaxKind::Unknown;
            scanError = ScanError::None;
        }

        SyntaxKind scan() override { return ignoreTrivia ? scanNextNonTrivia() : scanNext(); }

        int getPosition() const override { return pos; }

        SyntaxKind getToken() const override { return token; }

        QString getTokenValue() const override { return value; }

        int getTokenOffset() const override { return tokenOffset; }

        int getTokenLength() const override { return pos - tokenOffset; }

        ScanError getTokenError() const override { return scanError; }

    private:
        // 基准 `text.charCodeAt(i)`：越界得 NaN，与任何数字比较都为 false；这里用 -1 表示越界。
        unsigned int charCodeAt(int index) const
        {
            return (index >= 0 && index < len) ? text.at(index).unicode() : static_cast<unsigned int>(-1);
        }

        int scanHexDigits(int count)
        {
            int digits = 0;
            int hexValue = 0;
            while (digits < count)
            {
                const unsigned int ch = charCodeAt(pos);
                if (ch >= static_cast<unsigned int>(CharacterCodes::_0) &&
                    ch <= static_cast<unsigned int>(CharacterCodes::_9))
                {
                    hexValue = hexValue * 16 + static_cast<int>(ch) - static_cast<int>(CharacterCodes::_0);
                }
                else if (ch >= static_cast<unsigned int>(CharacterCodes::A) &&
                         ch <= static_cast<unsigned int>(CharacterCodes::F))
                {
                    hexValue = hexValue * 16 + static_cast<int>(ch) - static_cast<int>(CharacterCodes::A) + 10;
                }
                else if (ch >= static_cast<unsigned int>(CharacterCodes::a) &&
                         ch <= static_cast<unsigned int>(CharacterCodes::f))
                {
                    hexValue = hexValue * 16 + static_cast<int>(ch) - static_cast<int>(CharacterCodes::a) + 10;
                }
                else
                {
                    break;
                }
                pos++;
                digits++;
            }
            if (digits < count)
            {
                hexValue = -1;
            }
            return hexValue;
        }

        QString scanNumber()
        {
            const int start = pos;
            if (charCodeAt(pos) == static_cast<unsigned int>(CharacterCodes::_0))
            {
                pos++;
            }
            else
            {
                pos++;
                while (pos < len && isDigit(charCodeAt(pos)))
                {
                    pos++;
                }
            }
            if (pos < len && charCodeAt(pos) == static_cast<unsigned int>(CharacterCodes::dot))
            {
                pos++;
                if (pos < len && isDigit(charCodeAt(pos)))
                {
                    pos++;
                    while (pos < len && isDigit(charCodeAt(pos)))
                    {
                        pos++;
                    }
                }
                else
                {
                    scanError = ScanError::UnexpectedEndOfNumber;
                    return text.mid(start, pos - start);
                }
            }
            int end = pos;
            if (pos < len && (charCodeAt(pos) == static_cast<unsigned int>(CharacterCodes::E) ||
                              charCodeAt(pos) == static_cast<unsigned int>(CharacterCodes::e)))
            {
                pos++;
                // 基准原文即 `(pos < len && ch === plus) || ch === minus`（缺一层括号），照搬语义
                if ((pos < len && charCodeAt(pos) == static_cast<unsigned int>(CharacterCodes::plus)) ||
                    charCodeAt(pos) == static_cast<unsigned int>(CharacterCodes::minus))
                {
                    pos++;
                }
                if (pos < len && isDigit(charCodeAt(pos)))
                {
                    pos++;
                    while (pos < len && isDigit(charCodeAt(pos)))
                    {
                        pos++;
                    }
                    end = pos;
                }
                else
                {
                    scanError = ScanError::UnexpectedEndOfNumber;
                }
            }
            return text.mid(start, end - start);
        }

        QString scanString()
        {
            QString result;
            int start = pos;

            while (true)
            {
                if (pos >= len)
                {
                    result += text.mid(start, pos - start);
                    scanError = ScanError::UnexpectedEndOfString;
                    break;
                }
                const unsigned int ch = charCodeAt(pos);
                if (ch == static_cast<unsigned int>(CharacterCodes::doubleQuote))
                {
                    result += text.mid(start, pos - start);
                    pos++;
                    break;
                }
                if (ch == static_cast<unsigned int>(CharacterCodes::backslash))
                {
                    result += text.mid(start, pos - start);
                    pos++;
                    if (pos >= len)
                    {
                        scanError = ScanError::UnexpectedEndOfString;
                        break;
                    }
                    const unsigned int ch2 = charCodeAt(pos++);
                    if (ch2 == static_cast<unsigned int>(CharacterCodes::doubleQuote))
                    {
                        result += QStringLiteral("\"");
                    }
                    else if (ch2 == static_cast<unsigned int>(CharacterCodes::backslash))
                    {
                        result += QStringLiteral("\\");
                    }
                    else if (ch2 == static_cast<unsigned int>(CharacterCodes::slash))
                    {
                        result += QStringLiteral("/");
                    }
                    else if (ch2 == static_cast<unsigned int>(CharacterCodes::b))
                    {
                        result += QLatin1Char('\b');
                    }
                    else if (ch2 == static_cast<unsigned int>(CharacterCodes::f))
                    {
                        result += QLatin1Char('\f');
                    }
                    else if (ch2 == static_cast<unsigned int>(CharacterCodes::n))
                    {
                        result += QLatin1Char('\n');
                    }
                    else if (ch2 == static_cast<unsigned int>(CharacterCodes::r))
                    {
                        result += QLatin1Char('\r');
                    }
                    else if (ch2 == static_cast<unsigned int>(CharacterCodes::t))
                    {
                        result += QLatin1Char('\t');
                    }
                    else if (ch2 == static_cast<unsigned int>(CharacterCodes::u))
                    {
                        const int ch3 = scanHexDigits(4);
                        if (ch3 >= 0)
                        {
                            result += QString(QChar(static_cast<ushort>(ch3)));
                        }
                        else
                        {
                            scanError = ScanError::InvalidUnicode;
                        }
                    }
                    else
                    {
                        scanError = ScanError::InvalidEscapeCharacter;
                    }
                    start = pos;
                    continue;
                }
                if (ch <= 0x1F)
                {
                    if (isLineBreak(ch))
                    {
                        result += text.mid(start, pos - start);
                        scanError = ScanError::UnexpectedEndOfString;
                        break;
                    }
                    else
                    {
                        scanError = ScanError::InvalidCharacter;
                        // mark as error but continue with string
                    }
                }
                pos++;
            }
            return result;
        }

        SyntaxKind scanNext()
        {
            value = QStringLiteral("");
            scanError = ScanError::None;

            tokenOffset = pos;

            if (pos >= len)
            {
                // at the end
                tokenOffset = len;
                return token = SyntaxKind::EOF;
            }

            unsigned int code = charCodeAt(pos);
            // trivia: whitespace
            if (isWhitespace(code))
            {
                do
                {
                    pos++;
                    value += QString(QChar(static_cast<ushort>(code)));
                    code = charCodeAt(pos);
                } while (isWhitespace(code));

                return token = SyntaxKind::Trivia;
            }

            // trivia: newlines
            if (isLineBreak(code))
            {
                pos++;
                value += QString(QChar(static_cast<ushort>(code)));
                if (code == static_cast<unsigned int>(CharacterCodes::carriageReturn) &&
                    charCodeAt(pos) == static_cast<unsigned int>(CharacterCodes::lineFeed))
                {
                    pos++;
                    value += QLatin1Char('\n');
                }
                return token = SyntaxKind::LineBreakTrivia;
            }

            switch (static_cast<CharacterCodes>(code))
            {
                // tokens: []{}:,
                case CharacterCodes::openBrace: pos++; return token = SyntaxKind::OpenBraceToken;
                case CharacterCodes::closeBrace: pos++; return token = SyntaxKind::CloseBraceToken;
                case CharacterCodes::openBracket: pos++; return token = SyntaxKind::OpenBracketToken;
                case CharacterCodes::closeBracket: pos++; return token = SyntaxKind::CloseBracketToken;
                case CharacterCodes::colon: pos++; return token = SyntaxKind::ColonToken;
                case CharacterCodes::comma: pos++; return token = SyntaxKind::CommaToken;

                // strings
                case CharacterCodes::doubleQuote:
                    pos++;
                    value = scanString();
                    return token = SyntaxKind::StringLiteral;

                // comments
                case CharacterCodes::slash: {
                    const int start = pos - 1;
                    // Single-line comment
                    if (charCodeAt(pos + 1) == static_cast<unsigned int>(CharacterCodes::slash))
                    {
                        pos += 2;

                        while (pos < len)
                        {
                            if (isLineBreak(charCodeAt(pos)))
                            {
                                break;
                            }
                            pos++;
                        }
                        value = text.mid(start, pos - start);
                        return token = SyntaxKind::LineCommentTrivia;
                    }

                    // Multi-line comment
                    if (charCodeAt(pos + 1) == static_cast<unsigned int>(CharacterCodes::asterisk))
                    {
                        pos += 2;

                        const int safeLength = len - 1; // For lookahead.
                        bool commentClosed = false;
                        while (pos < safeLength)
                        {
                            const unsigned int ch = charCodeAt(pos);

                            if (ch == static_cast<unsigned int>(CharacterCodes::asterisk) &&
                                charCodeAt(pos + 1) == static_cast<unsigned int>(CharacterCodes::slash))
                            {
                                pos += 2;
                                commentClosed = true;
                                break;
                            }
                            pos++;
                        }

                        if (!commentClosed)
                        {
                            pos++;
                            scanError = ScanError::UnexpectedEndOfComment;
                        }

                        value = text.mid(start, pos - start);
                        return token = SyntaxKind::BlockCommentTrivia;
                    }
                    // just a single slash
                    value += QString(QChar(static_cast<ushort>(code)));
                    pos++;
                    return token = SyntaxKind::Unknown;
                }
                // numbers
                case CharacterCodes::minus:
                    value += QString(QChar(static_cast<ushort>(code)));
                    pos++;
                    if (pos == len || !isDigit(charCodeAt(pos)))
                    {
                        return token = SyntaxKind::Unknown;
                    }
                    [[fallthrough]];
                // found a minus, followed by a number so
                // we fall through to proceed with scanning
                // numbers
                case CharacterCodes::_0:
                case CharacterCodes::_1:
                case CharacterCodes::_2:
                case CharacterCodes::_3:
                case CharacterCodes::_4:
                case CharacterCodes::_5:
                case CharacterCodes::_6:
                case CharacterCodes::_7:
                case CharacterCodes::_8:
                case CharacterCodes::_9: value += scanNumber(); return token = SyntaxKind::NumericLiteral;
                // literals and unknown symbols
                default:
                    // is a literal? Read the full word.
                    while (pos < len && isUnknownContentCharacter(code))
                    {
                        pos++;
                        code = charCodeAt(pos);
                    }
                    if (tokenOffset != pos)
                    {
                        value = text.mid(tokenOffset, pos - tokenOffset);
                        // keywords: true, false, null
                        if (value == QStringLiteral("true"))
                        {
                            return token = SyntaxKind::TrueKeyword;
                        }
                        if (value == QStringLiteral("false"))
                        {
                            return token = SyntaxKind::FalseKeyword;
                        }
                        if (value == QStringLiteral("null"))
                        {
                            return token = SyntaxKind::NullKeyword;
                        }
                        return token = SyntaxKind::Unknown;
                    }
                    // some
                    value += QString(QChar(static_cast<ushort>(code)));
                    pos++;
                    return token = SyntaxKind::Unknown;
            }
        }

        bool isUnknownContentCharacter(unsigned int code) const
        {
            if (isWhitespace(code) || isLineBreak(code))
            {
                return false;
            }
            switch (static_cast<CharacterCodes>(code))
            {
                case CharacterCodes::closeBrace:
                case CharacterCodes::closeBracket:
                case CharacterCodes::openBrace:
                case CharacterCodes::openBracket:
                case CharacterCodes::doubleQuote:
                case CharacterCodes::colon:
                case CharacterCodes::comma:
                case CharacterCodes::slash: return false;
                default: return true;
            }
        }

        SyntaxKind scanNextNonTrivia()
        {
            SyntaxKind result = SyntaxKind::Unknown;
            do
            {
                result = scanNext();
            } while (static_cast<int>(result) >= static_cast<int>(SyntaxKind::LineCommentTrivia) &&
                     static_cast<int>(result) <= static_cast<int>(SyntaxKind::Trivia));
            return result;
        }

        const QString &text;
        const int len;
        const bool ignoreTrivia;
        int pos = 0;
        QString value;
        int tokenOffset = 0;
        SyntaxKind token = SyntaxKind::Unknown;
        ScanError scanError = ScanError::None;
    };

    return std::make_shared<Scanner>(text, ignoreTrivia);
}

// 前向声明：`getLocation` 先于 `visit`/`getNodeType` 定义（基准靠提升）。
inline bool visit(const QString &text, const JSONVisitor &visitor,
                  const ParseOptions &options = ParseOptions::DEFAULT());
inline NodeType getNodeType(const QVariant &value);

/**
 * For a given offset, evaluate the location in the JSON document. Each segment in the location path is either a property name or an array index.
 */
// json.ts:725 `export function getLocation(text: string, position: number): Location`
inline Location getLocation(const QString &text, int position)
{
    JSONPath segments; // strings or numbers
    struct EarlyReturn
    {
    };
    std::shared_ptr<Node> previousNode = nullptr;
    auto previousNodeInst = std::make_shared<Node>();
    previousNodeInst->value = QVariant(QVariantMap{});
    previousNodeInst->offset = 0;
    previousNodeInst->length = 0;
    previousNodeInst->type = NodeType::Object;
    bool isAtPropertyKey = false;
    auto setPreviousNode = [&](const QVariant &value, int offset, int length, NodeType type) {
        previousNodeInst->value = value;
        previousNodeInst->offset = offset;
        previousNodeInst->length = length;
        previousNodeInst->type = type;
        previousNodeInst->colonOffset.reset();
        previousNode = previousNodeInst;
    };

    JSONVisitor visitor;
    visitor.onObjectBegin = [&](int offset, int length) {
        if (position <= offset)
        {
            throw EarlyReturn{};
        }
        previousNode = nullptr;
        isAtPropertyKey = position > offset;
        segments.push_back(QStringLiteral("")); // push a placeholder (will be replaced)
    };
    visitor.onObjectProperty = [&](const QString &name, int offset, int length) {
        if (position < offset)
        {
            throw EarlyReturn{};
        }
        setPreviousNode(QVariant(name), offset, length, NodeType::Property);
        segments.back() = name;
        if (position <= offset + length)
        {
            throw EarlyReturn{};
        }
    };
    visitor.onObjectEnd = [&](int offset, int length) {
        if (position <= offset)
        {
            throw EarlyReturn{};
        }
        previousNode = nullptr;
        segments.pop_back();
    };
    visitor.onArrayBegin = [&](int offset, int length) {
        if (position <= offset)
        {
            throw EarlyReturn{};
        }
        previousNode = nullptr;
        segments.push_back(0);
    };
    visitor.onArrayEnd = [&](int offset, int length) {
        if (position <= offset)
        {
            throw EarlyReturn{};
        }
        previousNode = nullptr;
        segments.pop_back();
    };
    visitor.onLiteralValue = [&](const QVariant &value, int offset, int length) {
        if (position < offset)
        {
            throw EarlyReturn{};
        }
        setPreviousNode(value, offset, length, getNodeType(value));

        if (position <= offset + length)
        {
            throw EarlyReturn{};
        }
    };
    visitor.onSeparator = [&](const QString &sep, int offset, int length) {
        if (position <= offset)
        {
            throw EarlyReturn{};
        }
        if (sep == QStringLiteral(":") && previousNode && previousNode->type == NodeType::Property)
        {
            previousNode->colonOffset = offset;
            isAtPropertyKey = false;
            previousNode = nullptr;
        }
        else if (sep == QStringLiteral(","))
        {
            const Segment last = segments.back();
            if (std::holds_alternative<int>(last))
            {
                segments.back() = std::get<int>(last) + 1;
            }
            else
            {
                isAtPropertyKey = true;
                segments.back() = QStringLiteral("");
            }
            previousNode = nullptr;
        }
    };

    try
    {
        visit(text, visitor);
    }
    catch (const EarlyReturn &)
    {
        // 基准 `if (e !== earlyReturnException) throw e;`：只吞自己的哨兵。
    }

    Location location;
    location.path = segments;
    location.previousNode = previousNode;
    location.isAtPropertyKey = isAtPropertyKey;
    location.matches = [segments](const JSONPath &pattern) {
        int k = 0;
        for (int i = 0; k < static_cast<int>(pattern.size()) && i < static_cast<int>(segments.size()); i++)
        {
            if (pattern[static_cast<size_t>(k)] == segments[static_cast<size_t>(i)] ||
                (std::holds_alternative<QString>(pattern[static_cast<size_t>(k)]) &&
                 std::get<QString>(pattern[static_cast<size_t>(k)]) == QStringLiteral("*")))
            {
                k++;
            }
            else if (!(std::holds_alternative<QString>(pattern[static_cast<size_t>(k)]) &&
                       std::get<QString>(pattern[static_cast<size_t>(k)]) == QStringLiteral("**")))
            {
                return false;
            }
        }
        return k == static_cast<int>(pattern.size());
    };
    return location;
}

/**
 * Safely assigns `value` to `obj[key]`, using `Object.defineProperty` for the
 * `__proto__` key so that the own property is preserved without triggering the
 * prototype setter (prototype pollution).
 */
// json.ts:847 `export function setObjectProperty(obj: Record<string, unknown>, key: string, value: unknown): void`
// 承载：`QVariantMap` 的键不是 JS 原型链，`__proto__` 与普通键同路径，故单分支赋值。
inline void setObjectProperty(QVariantMap &obj, const QString &key, const QVariant &value) { obj[key] = value; }

/**
 * Parses the given text and returns the object the JSON content represents. On invalid input, the parser tries to be as fault tolerant as possible, but still return a result.
 * Therefore always check the errors list to find out if the input was valid.
 */
// json.ts:864 `export function parse(text: string, errors: ParseError[] = [], options: ParseOptions = ParseOptions.DEFAULT): any`
// 承载：容器值在 `onObjectEnd`/`onArrayEnd` 才并入父容器（基准靠 JS 引用语义提前挂接，结果等价）。
inline QVariant parse(const QString &text, std::vector<ParseError> &errors,
                      const ParseOptions &options = ParseOptions::DEFAULT())
{
    std::optional<QString> currentProperty;
    std::vector<QVariant> parents;
    parents.emplace_back(QVariantList{}); // currentParent

    auto onValue = [&](const QVariant &value) {
        QVariant &currentParent = parents.back();
        if (currentParent.typeId() == QMetaType::QVariantList)
        {
            QVariantList list = currentParent.toList();
            list.push_back(value);
            currentParent = QVariant(list);
        }
        else if (currentProperty.has_value())
        {
            QVariantMap map = currentParent.toMap();
            setObjectProperty(map, *currentProperty, value);
            currentParent = QVariant(map);
        }
    };

    JSONVisitor visitor;
    visitor.onObjectBegin = [&](int, int) {
        parents.emplace_back(QVariantMap{});
        currentProperty.reset();
    };
    visitor.onObjectProperty = [&](const QString &name, int, int) { currentProperty = name; };
    visitor.onObjectEnd = [&](int, int) {
        const QVariant done = parents.back();
        parents.pop_back();
        onValue(done);
    };
    visitor.onArrayBegin = [&](int, int) {
        parents.emplace_back(QVariantList{});
        currentProperty.reset();
    };
    visitor.onArrayEnd = [&](int, int) {
        const QVariant done = parents.back();
        parents.pop_back();
        onValue(done);
    };
    visitor.onLiteralValue = [&](const QVariant &value, int, int) { onValue(value); };
    visitor.onError = [&](ParseErrorCode error, int offset, int length) {
        errors.push_back(ParseError{error, offset, length});
    };
    visit(text, visitor, options);
    return parents.front().toList().value(0);
}

inline QVariant parse(const QString &text)
{
    std::vector<ParseError> errors;
    return parse(text, errors, ParseOptions::DEFAULT());
}

/**
 * Parses the given text and returns a tree representation the JSON content. On invalid input, the parser tries to be as fault tolerant as possible, but still return a result.
 */
// json.ts:914 `export function parseTree(...): Node`
inline std::unique_ptr<Node> parseTree(const QString &text, std::vector<ParseError> &errors,
                                       const ParseOptions &options = ParseOptions::DEFAULT())
{
    auto root = std::make_unique<Node>();
    root->type = NodeType::Array;
    root->offset = -1;
    root->length = -1; // artificial root
    Node *currentParent = root.get();

    auto ensurePropertyComplete = [&](int endOffset) {
        if (currentParent->type == NodeType::Property)
        {
            currentParent->length = endOffset - currentParent->offset;
            currentParent = currentParent->parent;
        }
    };

    auto onValue = [&](std::unique_ptr<Node> valueNode) -> Node * {
        Node *raw = valueNode.get();
        raw->parent = currentParent;
        currentParent->children.push_back(std::move(valueNode));
        return raw;
    };

    JSONVisitor visitor;
    visitor.onObjectBegin = [&](int offset, int) {
        auto node = std::make_unique<Node>();
        node->type = NodeType::Object;
        node->offset = offset;
        node->length = -1;
        currentParent = onValue(std::move(node));
    };
    visitor.onObjectProperty = [&](const QString &name, int offset, int length) {
        auto propertyNode = std::make_unique<Node>();
        propertyNode->type = NodeType::Property;
        propertyNode->offset = offset;
        propertyNode->length = -1;
        currentParent = onValue(std::move(propertyNode));
        auto stringNode = std::make_unique<Node>();
        stringNode->type = NodeType::String;
        stringNode->value = QVariant(name);
        stringNode->offset = offset;
        stringNode->length = length;
        stringNode->parent = currentParent;
        currentParent->children.push_back(std::move(stringNode));
    };
    visitor.onObjectEnd = [&](int offset, int length) {
        currentParent->length = offset + length - currentParent->offset;
        currentParent = currentParent->parent;
        ensurePropertyComplete(offset + length);
    };
    visitor.onArrayBegin = [&](int offset, int) {
        auto node = std::make_unique<Node>();
        node->type = NodeType::Array;
        node->offset = offset;
        node->length = -1;
        currentParent = onValue(std::move(node));
    };
    visitor.onArrayEnd = [&](int offset, int length) {
        currentParent->length = offset + length - currentParent->offset;
        currentParent = currentParent->parent;
        ensurePropertyComplete(offset + length);
    };
    visitor.onLiteralValue = [&](const QVariant &value, int offset, int length) {
        auto node = std::make_unique<Node>();
        node->type = getNodeType(value);
        node->offset = offset;
        node->length = length;
        node->value = value;
        onValue(std::move(node));
        ensurePropertyComplete(offset + length);
    };
    visitor.onSeparator = [&](const QString &sep, int offset, int) {
        if (currentParent->type == NodeType::Property)
        {
            if (sep == QStringLiteral(":"))
            {
                currentParent->colonOffset = offset;
            }
            else if (sep == QStringLiteral(","))
            {
                ensurePropertyComplete(offset);
            }
        }
    };
    visitor.onError = [&](ParseErrorCode error, int offset, int length) {
        errors.push_back(ParseError{error, offset, length});
    };
    visit(text, visitor, options);

    if (root->children.empty() || !root->children.front())
    {
        return nullptr;
    }
    std::unique_ptr<Node> result = std::move(root->children.front());
    root->children.clear();
    result->parent = nullptr; // 基准 `delete result.parent`
    return result;
}

inline std::unique_ptr<Node> parseTree(const QString &text)
{
    std::vector<ParseError> errors;
    return parseTree(text, errors, ParseOptions::DEFAULT());
}

/**
 * Finds the node at the given path in a JSON DOM.
 */
// json.ts:979 `export function findNodeAtLocation(root: Node, path: JSONPath): Node | undefined`
inline const Node *findNodeAtLocation(const Node *root, const JSONPath &path)
{
    if (!root)
    {
        return nullptr;
    }
    const Node *node = root;
    for (const Segment &segment : path)
    {
        if (std::holds_alternative<QString>(segment))
        {
            if (node->type != NodeType::Object)
            {
                return nullptr;
            }
            bool found = false;
            for (const auto &propertyNode : node->children)
            {
                if (!propertyNode->children.empty() && propertyNode->children.front() &&
                    propertyNode->children.front()->value.has_value() &&
                    propertyNode->children.front()->value->toString() == std::get<QString>(segment))
                {
                    node = propertyNode->children.size() > 1 ? propertyNode->children[1].get() : nullptr;
                    found = true;
                    break;
                }
            }
            if (!found)
            {
                return nullptr;
            }
        }
        else
        {
            const int index = std::get<int>(segment);
            if (node->type != NodeType::Array || index < 0 || index >= static_cast<int>(node->children.size()))
            {
                return nullptr;
            }
            node = node->children[static_cast<size_t>(index)].get();
        }
    }
    return node;
}

/**
 * Gets the JSON path of the given JSON DOM node
 */
// json.ts:1014 `export function getNodePath(node: Node): JSONPath`
inline JSONPath getNodePath(const Node *node)
{
    if (!node || !node->parent)
    {
        return {};
    }
    JSONPath path = getNodePath(node->parent);
    if (node->parent->type == NodeType::Property)
    {
        const QVariant key = node->parent->children.front()->value.value_or(QVariant());
        path.push_back(key.toString());
    }
    else if (node->parent->type == NodeType::Array)
    {
        for (size_t index = 0; index < node->parent->children.size(); index++)
        {
            if (node->parent->children[index].get() == node)
            {
                path.push_back(static_cast<int>(index));
                break;
            }
        }
    }
    return path;
}

/**
 * Evaluates the JavaScript object of the given JSON DOM node
 */
// json.ts:1034 `export function getNodeValue(node: Node): any`
inline QVariant getNodeValue(const Node *node)
{
    switch (node->type)
    {
        case NodeType::Array: {
            QVariantList list;
            for (const auto &child : node->children)
            {
                list.push_back(getNodeValue(child.get()));
            }
            return QVariant(list);
        }
        case NodeType::Object: {
            QVariantMap obj;
            for (const auto &prop : node->children)
            {
                const Node *valueNode = prop->children.size() > 1 ? prop->children[1].get() : nullptr;
                if (valueNode)
                {
                    obj[prop->children.front()->value->toString()] = getNodeValue(valueNode);
                }
            }
            return QVariant(obj);
        }
        case NodeType::Null:
        case NodeType::String:
        case NodeType::Number:
        case NodeType::Boolean: return node->value.value_or(QVariant());
        default: return QVariant();
    }
}

// json.ts:1059 `export function contains(node: Node, offset: number, includeRightBound = false): boolean`
inline bool contains(const Node *node, int offset, bool includeRightBound = false)
{
    return (offset >= node->offset && offset < (node->offset + node->length)) ||
           (includeRightBound && (offset == (node->offset + node->length)));
}

/**
 * Finds the most inner node at the given offset. If includeRightBound is set, also finds nodes that end at the given offset.
 */
// json.ts:1066 `export function findNodeAtOffset(...)`
inline const Node *findNodeAtOffset(const Node *node, int offset, bool includeRightBound = false)
{
    if (contains(node, offset, includeRightBound))
    {
        for (size_t i = 0; i < node->children.size() && node->children[i]->offset <= offset; i++)
        {
            const Node *item = findNodeAtOffset(node->children[i].get(), offset, includeRightBound);
            if (item)
            {
                return item;
            }
        }
        return node;
    }
    return nullptr;
}

/**
 * Parses the given text and invokes the visitor functions for each object, array and literal reached.
 */
// json.ts:1087 `export function visit(text: string, visitor: JSONVisitor, options: ParseOptions = ParseOptions.DEFAULT): any`
// 承载：基准返回 `any`，实际只返回 `true`/`false`，落 `bool`。
inline bool visit(const QString &text, const JSONVisitor &visitor, const ParseOptions &options)
{
    const auto _scanner = createScanner(text, false);

    auto toNoArgVisit =
        [&](const std::optional<std::function<void(int, int)>> &visitFunction) -> std::function<void()> {
        if (!visitFunction)
        {
            return [] {};
        }
        return
            [visitFunction, _scanner]() { (*visitFunction)(_scanner->getTokenOffset(), _scanner->getTokenLength()); };
    };
    auto toOneArgVisitString = [&](const std::optional<std::function<void(const QString &, int, int)>> &visitFunction)
        -> std::function<void(const QString &)> {
        if (!visitFunction)
        {
            return [](const QString &) {};
        }
        return [visitFunction, _scanner](const QString &arg) {
            (*visitFunction)(arg, _scanner->getTokenOffset(), _scanner->getTokenLength());
        };
    };
    auto toOneArgVisitLiteral = [&](const std::optional<std::function<void(const QVariant &, int, int)>> &visitFunction)
        -> std::function<void(const QVariant &)> {
        if (!visitFunction)
        {
            return [](const QVariant &) {};
        }
        return [visitFunction, _scanner](const QVariant &arg) {
            (*visitFunction)(arg, _scanner->getTokenOffset(), _scanner->getTokenLength());
        };
    };
    auto toOneArgVisitError = [&](const std::optional<std::function<void(ParseErrorCode, int, int)>> &visitFunction)
        -> std::function<void(ParseErrorCode)> {
        if (!visitFunction)
        {
            return [](ParseErrorCode) {};
        }
        return [visitFunction, _scanner](ParseErrorCode arg) {
            (*visitFunction)(arg, _scanner->getTokenOffset(), _scanner->getTokenLength());
        };
    };

    const std::function<void()> onObjectBegin = toNoArgVisit(visitor.onObjectBegin);
    const std::function<void(const QString &)> onObjectProperty = toOneArgVisitString(visitor.onObjectProperty);
    const std::function<void()> onObjectEnd = toNoArgVisit(visitor.onObjectEnd);
    const std::function<void()> onArrayBegin = toNoArgVisit(visitor.onArrayBegin);
    const std::function<void()> onArrayEnd = toNoArgVisit(visitor.onArrayEnd);
    const std::function<void(const QVariant &)> onLiteralValue = toOneArgVisitLiteral(visitor.onLiteralValue);
    const std::function<void(const QString &)> onSeparator = toOneArgVisitString(visitor.onSeparator);
    const std::function<void()> onComment = toNoArgVisit(visitor.onComment);
    const std::function<void(ParseErrorCode)> onError = toOneArgVisitError(visitor.onError);

    const bool disallowComments = options.disallowComments.value_or(false);
    const bool allowTrailingComma = options.allowTrailingComma.value_or(false);

    std::function<SyntaxKind()> scanNext;
    std::function<void(ParseErrorCode, std::vector<SyntaxKind>, std::vector<SyntaxKind>)> handleError;

    handleError = [&](ParseErrorCode error, std::vector<SyntaxKind> skipUntilAfter, std::vector<SyntaxKind> skipUntil) {
        onError(error);
        if (skipUntilAfter.size() + skipUntil.size() > 0)
        {
            SyntaxKind token = _scanner->getToken();
            while (token != SyntaxKind::EOF)
            {
                if (std::find(skipUntilAfter.begin(), skipUntilAfter.end(), token) != skipUntilAfter.end())
                {
                    scanNext();
                    break;
                }
                else if (std::find(skipUntil.begin(), skipUntil.end(), token) != skipUntil.end())
                {
                    break;
                }
                token = scanNext();
            }
        }
    };

    scanNext = [&]() -> SyntaxKind {
        while (true)
        {
            const SyntaxKind token = _scanner->scan();
            switch (_scanner->getTokenError())
            {
                case ScanError::InvalidUnicode: handleError(ParseErrorCode::InvalidUnicode, {}, {}); break;
                case ScanError::InvalidEscapeCharacter:
                    handleError(ParseErrorCode::InvalidEscapeCharacter, {}, {});
                    break;
                case ScanError::UnexpectedEndOfNumber:
                    handleError(ParseErrorCode::UnexpectedEndOfNumber, {}, {});
                    break;
                case ScanError::UnexpectedEndOfComment:
                    if (!disallowComments)
                    {
                        handleError(ParseErrorCode::UnexpectedEndOfComment, {}, {});
                    }
                    break;
                case ScanError::UnexpectedEndOfString:
                    handleError(ParseErrorCode::UnexpectedEndOfString, {}, {});
                    break;
                case ScanError::InvalidCharacter: handleError(ParseErrorCode::InvalidCharacter, {}, {}); break;
                case ScanError::None: break;
            }
            switch (token)
            {
                case SyntaxKind::LineCommentTrivia:
                case SyntaxKind::BlockCommentTrivia:
                    if (disallowComments)
                    {
                        handleError(ParseErrorCode::InvalidCommentToken, {}, {});
                    }
                    else
                    {
                        onComment();
                    }
                    break;
                case SyntaxKind::Unknown: handleError(ParseErrorCode::InvalidSymbol, {}, {}); break;
                case SyntaxKind::Trivia:
                case SyntaxKind::LineBreakTrivia: break;
                default: return token;
            }
        }
    };

    std::function<bool(bool)> parseString;
    std::function<bool()> parseLiteral;
    std::function<bool()> parseProperty;
    std::function<bool()> parseObject;
    std::function<bool()> parseArray;
    std::function<bool()> parseValue;

    parseString = [&](bool isValue) -> bool {
        const QString value = _scanner->getTokenValue();
        if (isValue)
        {
            onLiteralValue(QVariant(value));
        }
        else
        {
            onObjectProperty(value);
        }
        scanNext();
        return true;
    };

    parseLiteral = [&]() -> bool {
        switch (_scanner->getToken())
        {
            case SyntaxKind::NumericLiteral: {
                double value = 0;
                bool ok = false;
                // 基准 `JSON.parse(_scanner.getTokenValue())`：此处按数值字面量解析，语义等价。
                const double parsed = _scanner->getTokenValue().toDouble(&ok);
                if (ok)
                {
                    value = parsed;
                }
                else
                {
                    handleError(ParseErrorCode::InvalidNumberFormat, {}, {});
                }
                onLiteralValue(QVariant(value));
                break;
            }
            case SyntaxKind::NullKeyword: onLiteralValue(QVariant()); break;
            case SyntaxKind::TrueKeyword: onLiteralValue(QVariant(true)); break;
            case SyntaxKind::FalseKeyword: onLiteralValue(QVariant(false)); break;
            default: return false;
        }
        scanNext();
        return true;
    };

    parseProperty = [&]() -> bool {
        if (_scanner->getToken() != SyntaxKind::StringLiteral)
        {
            handleError(ParseErrorCode::PropertyNameExpected, {},
                        {SyntaxKind::CloseBraceToken, SyntaxKind::CommaToken});
            return false;
        }
        parseString(false);
        if (_scanner->getToken() == SyntaxKind::ColonToken)
        {
            onSeparator(QStringLiteral(":"));
            scanNext(); // consume colon

            if (!parseValue())
            {
                handleError(ParseErrorCode::ValueExpected, {}, {SyntaxKind::CloseBraceToken, SyntaxKind::CommaToken});
            }
        }
        else
        {
            handleError(ParseErrorCode::ColonExpected, {}, {SyntaxKind::CloseBraceToken, SyntaxKind::CommaToken});
        }
        return true;
    };

    parseObject = [&]() -> bool {
        onObjectBegin();
        scanNext(); // consume open brace

        bool needsComma = false;
        while (_scanner->getToken() != SyntaxKind::CloseBraceToken && _scanner->getToken() != SyntaxKind::EOF)
        {
            if (_scanner->getToken() == SyntaxKind::CommaToken)
            {
                if (!needsComma)
                {
                    handleError(ParseErrorCode::ValueExpected, {}, {});
                }
                onSeparator(QStringLiteral(","));
                scanNext(); // consume comma
                if (_scanner->getToken() == SyntaxKind::CloseBraceToken && allowTrailingComma)
                {
                    break;
                }
            }
            else if (needsComma)
            {
                handleError(ParseErrorCode::CommaExpected, {}, {});
            }
            if (!parseProperty())
            {
                handleError(ParseErrorCode::ValueExpected, {}, {SyntaxKind::CloseBraceToken, SyntaxKind::CommaToken});
            }
            needsComma = true;
        }
        onObjectEnd();
        if (_scanner->getToken() != SyntaxKind::CloseBraceToken)
        {
            handleError(ParseErrorCode::CloseBraceExpected, {SyntaxKind::CloseBraceToken}, {});
        }
        else
        {
            scanNext(); // consume close brace
        }
        return true;
    };

    parseArray = [&]() -> bool {
        onArrayBegin();
        scanNext(); // consume open bracket

        bool needsComma = false;
        while (_scanner->getToken() != SyntaxKind::CloseBracketToken && _scanner->getToken() != SyntaxKind::EOF)
        {
            if (_scanner->getToken() == SyntaxKind::CommaToken)
            {
                if (!needsComma)
                {
                    handleError(ParseErrorCode::ValueExpected, {}, {});
                }
                onSeparator(QStringLiteral(","));
                scanNext(); // consume comma
                if (_scanner->getToken() == SyntaxKind::CloseBracketToken && allowTrailingComma)
                {
                    break;
                }
            }
            else if (needsComma)
            {
                handleError(ParseErrorCode::CommaExpected, {}, {});
            }
            if (!parseValue())
            {
                handleError(ParseErrorCode::ValueExpected, {}, {SyntaxKind::CloseBracketToken, SyntaxKind::CommaToken});
            }
            needsComma = true;
        }
        onArrayEnd();
        if (_scanner->getToken() != SyntaxKind::CloseBracketToken)
        {
            handleError(ParseErrorCode::CloseBracketExpected, {SyntaxKind::CloseBracketToken}, {});
        }
        else
        {
            scanNext(); // consume close bracket
        }
        return true;
    };

    parseValue = [&]() -> bool {
        switch (_scanner->getToken())
        {
            case SyntaxKind::OpenBracketToken: return parseArray();
            case SyntaxKind::OpenBraceToken: return parseObject();
            case SyntaxKind::StringLiteral: return parseString(true);
            default: return parseLiteral();
        }
    };

    scanNext();
    if (_scanner->getToken() == SyntaxKind::EOF)
    {
        if (options.allowEmptyContent.value_or(false))
        {
            return true;
        }
        handleError(ParseErrorCode::ValueExpected, {}, {});
        return false;
    }
    if (!parseValue())
    {
        handleError(ParseErrorCode::ValueExpected, {}, {});
        return false;
    }
    if (_scanner->getToken() != SyntaxKind::EOF)
    {
        handleError(ParseErrorCode::EndOfFileExpected, {}, {});
    }
    return true;
}

// json.ts:1329 `export function getNodeType(value: unknown): NodeType`
inline NodeType getNodeType(const QVariant &value)
{
    switch (value.typeId())
    {
        case QMetaType::Bool: return NodeType::Boolean;
        case QMetaType::Int:
        case QMetaType::UInt:
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
        case QMetaType::Double:
        case QMetaType::Float: return NodeType::Number;
        case QMetaType::QString: return NodeType::String;
        case QMetaType::QVariantList: return NodeType::Array;
        case QMetaType::QVariantMap:
        case QMetaType::QVariantHash: return NodeType::Object;
        case QMetaType::UnknownType: return NodeType::Null;
        default: return NodeType::Null;
    }
}

} // namespace nextpilot::plotscope::base
