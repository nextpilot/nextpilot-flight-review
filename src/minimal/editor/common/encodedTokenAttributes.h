// 本文件对位 VSCode 1.148.0 src/vs/editor/common/encodedTokenAttributes.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::encodedTokenAttributes {

// 对位 encodedTokenAttributes.ts :9 const enum LanguageId
enum class LanguageId
{
    Null = 0,
    PlainText = 1,
};

// 对位 encodedTokenAttributes.ts :17 const enum FontStyle
enum class FontStyle
{
    NotSet = -1,
    None = 0,
    Italic = 1,
    Bold = 2,
    Underline = 4,
    Strikethrough = 8,
};

// 对位 encodedTokenAttributes.ts :29 const enum ColorId
enum class ColorId
{
    None = 0,
    DefaultForeground = 1,
    DefaultBackground = 2,
};

// 对位 encodedTokenAttributes.ts :38 const enum StandardTokenType
enum class StandardTokenType
{
    Other = 0,
    Comment = 1,
    String = 2,
    RegEx = 3,
};

// 对位 encodedTokenAttributes.ts :67 const enum MetadataConsts
enum class MetadataConsts
{
    LANGUAGEID_OFFSET = 0,
    TOKEN_TYPE_OFFSET = 8,
    BALANCED_BRACKETS_OFFSET = 10,
    FONT_STYLE_OFFSET = 11,
    FOREGROUND_OFFSET = 15,
    BACKGROUND_OFFSET = 24,
};

class TokenMetadata;
struct ITokenPresentation;

// 对位 encodedTokenAttributes.ts :99 class TokenMetadata
class TokenMetadata
{
public:
    std::any foreground;
    std::any italic;
    std::any bold;
    std::any underline;
    std::any strikethrough;
};

// 对位 encodedTokenAttributes.ts :187 interface ITokenPresentation
struct ITokenPresentation
{
    std::any foreground;
    bool italic;
    bool bold;
    bool underline;
    bool strikethrough;
};

} // namespace nextpilot::plotscope::editor::encodedTokenAttributes
