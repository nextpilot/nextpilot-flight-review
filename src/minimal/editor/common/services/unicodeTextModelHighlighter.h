// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/unicodeTextModelHighlighter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::unicodeTextModelHighlighter {

// 对位 unicodeTextModelHighlighter.ts :137 const enum UnicodeHighlighterReasonKind
enum class UnicodeHighlighterReasonKind
{
};

// 对位 unicodeTextModelHighlighter.ts :244 const enum SimpleHighlightReason
enum class SimpleHighlightReason
{
    None = 0,
    NonBasicASCII = 1,
    Invisible = 2,
    Ambiguous = 3,
};

class UnicodeTextModelHighlighter;
class CodePointHighlighter;
struct IUnicodeCharacterSearcherTarget;
struct UnicodeHighlighterOptions;

// 对位 unicodeTextModelHighlighter.ts :13 class UnicodeTextModelHighlighter
class UnicodeTextModelHighlighter
{
public:
    std::any kind;
    QString confusableWith;
    std::vector<QString> notAmbiguousInLocales;
    std::vector<double> allowedCodePoints;
    std::any ambiguousCharacters;
    bool nonBasicASCII;
    bool invisibleCharacters;
    bool includeComments;
    bool includeStrings;
    std::vector<QString> allowedLocales;
};

// 对位 unicodeTextModelHighlighter.ts :141 type UnicodeHighlighterReason
using UnicodeHighlighterReason = std::any;

// 对位 unicodeTextModelHighlighter.ts :151 class CodePointHighlighter
class CodePointHighlighter
{
public:
    std::vector<double> allowedCodePoints;
    std::any ambiguousCharacters;
    bool nonBasicASCII;
    bool invisibleCharacters;
    bool includeComments;
    bool includeStrings;
    std::vector<QString> allowedLocales;
};

// 对位 unicodeTextModelHighlighter.ts :251 interface IUnicodeCharacterSearcherTarget
struct IUnicodeCharacterSearcherTarget
{
};

// 对位 unicodeTextModelHighlighter.ts :256 interface UnicodeHighlighterOptions
struct UnicodeHighlighterOptions
{
    bool nonBasicASCII;
    bool ambiguousCharacters;
    bool invisibleCharacters;
    bool includeComments;
    bool includeStrings;
    std::vector<double> allowedCodePoints;
    std::vector<QString> allowedLocales;
};

} // namespace nextpilot::plotscope::editor::unicodeTextModelHighlighter
