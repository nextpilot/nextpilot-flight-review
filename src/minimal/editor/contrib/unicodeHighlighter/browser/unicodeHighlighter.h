// 本文件对位 VSCode 1.148.0 src/vs/editor/common/unicodeHighlighter/browser/unicodeHighlighter.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::unicodeHighlighter_browser_unicodeHighlighter {

class UnicodeHighlighter;
struct UnicodeHighlighterDecorationInfo;
class DocumentUnicodeHighlighter;
class ViewportUnicodeHighlighter;
class UnicodeHighlighterHover;
class UnicodeHighlighterHoverParticipant;
class Decorations;
struct IDisableUnicodeHighlightAction;
class DisableHighlightingInCommentsAction;
class DisableHighlightingInStringsAction;
class DisableHighlightingOfAmbiguousCharactersAction;
class DisableHighlightingOfInvisibleCharactersAction;
class DisableHighlightingOfNonBasicAsciiCharactersAction;
struct ShowExcludeOptionsArgs;
class ShowExcludeOptions;

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :37 const warningIcon
inline const std::any warningIcon{};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :39 class UnicodeHighlighter
class UnicodeHighlighter
{
public:
    std::any highlighter;
    std::any options;
    std::any bannerController;
    std::any bannerClosed;
    std::any editor;
    std::any message;
    std::any command;
    std::any id;
    std::any icon;
    std::any actions;
    std::any label;
    std::any href;
    std::function<void()> onClose;
    std::any nonBasicASCII;
    std::any ambiguousCharacters;
    std::any invisibleCharacters;
    std::any includeComments;
    std::any includeStrings;
    std::any allowedCodePoints;
    std::any allowedLocales;
    std::any reason;
    bool inComment;
    bool inString;
    std::any allowedCharacters;
    std::any model;
    std::any updateSoon;
    std::function<void()> updateState;
    std::any range;
    std::any ranges;
    std::any ambiguousCharacterCount;
    std::any invisibleCharacterCount;
    std::any nonBasicAsciiCharacterCount;
    std::any hasMore;
    std::any owner;
    std::any decoration;
    std::any hoverOrdinal;
    std::any codePoint;
    std::any description;
    std::any stickiness;
    std::any className;
    std::any showIfCollapsed;
    std::any overviewRuler;
    std::any minimap;
    std::any hideInCommentTokens;
    std::any hideInStringTokens;
    QString shortLabel;
    std::any precondition;
    std::any title;
    std::any f1;
    std::any run;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :191 interface UnicodeHighlighterDecorationInfo
struct UnicodeHighlighterDecorationInfo
{
    std::any reason;
    bool inComment;
    bool inString;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :215 class DocumentUnicodeHighlighter
class DocumentUnicodeHighlighter
{
public:
    std::any model;
    std::any updateSoon;
    std::any editor;
    std::any options;
    std::function<void()> updateState;
    std::any range;
    std::any reason;
    std::any inComment;
    std::any inString;
    std::any ranges;
    std::any ambiguousCharacterCount;
    std::any invisibleCharacterCount;
    std::any nonBasicAsciiCharacterCount;
    std::any hasMore;
    std::any owner;
    std::any decoration;
    std::any hoverOrdinal;
    std::any codePoint;
    std::any description;
    std::any stickiness;
    std::any className;
    std::any showIfCollapsed;
    std::any overviewRuler;
    std::any minimap;
    std::any hideInCommentTokens;
    std::any hideInStringTokens;
    QString shortLabel;
    std::any id;
    std::any label;
    std::any precondition;
    std::any title;
    std::any f1;
    std::any run;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :300 class ViewportUnicodeHighlighter
class ViewportUnicodeHighlighter
{
public:
    std::any model;
    std::any updateSoon;
    std::any editor;
    std::any options;
    std::function<void()> updateState;
    std::any ranges;
    std::any ambiguousCharacterCount;
    std::any invisibleCharacterCount;
    std::any nonBasicAsciiCharacterCount;
    std::any hasMore;
    std::any reason;
    std::any inComment;
    std::any inString;
    std::any owner;
    std::any range;
    std::any decoration;
    std::any hoverOrdinal;
    std::any codePoint;
    std::any description;
    std::any stickiness;
    std::any className;
    std::any showIfCollapsed;
    std::any overviewRuler;
    std::any minimap;
    std::any hideInCommentTokens;
    std::any hideInStringTokens;
    QString shortLabel;
    std::any id;
    std::any label;
    std::any precondition;
    std::any title;
    std::any f1;
    std::any run;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :397 class UnicodeHighlighterHover
class UnicodeHighlighterHover
{
public:
    std::any owner;
    std::any range;
    std::any decoration;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :415 class UnicodeHighlighterHoverParticipant
class UnicodeHighlighterHoverParticipant
{
public:
    std::any hoverOrdinal;
    std::any editor;
    std::any codePoint;
    std::any reason;
    std::any inComment;
    std::any inString;
    std::any description;
    std::any stickiness;
    std::any className;
    std::any showIfCollapsed;
    std::any overviewRuler;
    std::any minimap;
    std::any hideInCommentTokens;
    std::any hideInStringTokens;
    QString shortLabel;
    std::any id;
    std::any label;
    std::any precondition;
    std::any title;
    std::any f1;
    std::any run;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :545 class Decorations
class Decorations
{
public:
    std::any description;
    std::any stickiness;
    std::any className;
    std::any showIfCollapsed;
    std::any overviewRuler;
    std::any minimap;
    std::any hideInCommentTokens;
    std::any hideInStringTokens;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :574 interface IDisableUnicodeHighlightAction
struct IDisableUnicodeHighlightAction
{
    QString shortLabel;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :578 class DisableHighlightingInCommentsAction
class DisableHighlightingInCommentsAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :601 class DisableHighlightingInStringsAction
class DisableHighlightingInStringsAction
{
public:
    std::any id;
    std::any label;
    std::any precondition;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :624 class DisableHighlightingOfAmbiguousCharactersAction
class DisableHighlightingOfAmbiguousCharactersAction
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any f1;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :648 class DisableHighlightingOfInvisibleCharactersAction
class DisableHighlightingOfInvisibleCharactersAction
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any f1;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :672 class DisableHighlightingOfNonBasicAsciiCharactersAction
class DisableHighlightingOfNonBasicAsciiCharactersAction
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any f1;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :696 interface ShowExcludeOptionsArgs
struct ShowExcludeOptionsArgs
{
    double codePoint;
    std::any reason;
    bool inComment;
    bool inString;
};

// 对位 unicodeHighlighter/browser/unicodeHighlighter.ts :703 class ShowExcludeOptions
class ShowExcludeOptions
{
public:
    std::any id;
    std::any title;
    std::any precondition;
    std::any f1;
    std::any label;
    std::any run;
};

} // namespace nextpilot::plotscope::editor::unicodeHighlighter_browser_unicodeHighlighter
