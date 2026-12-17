// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/languageConfiguration.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::languageConfiguration {

// 对位 languageConfiguration.ts :224 enum IndentAction
enum class IndentAction
{
    None = 0,
    Indent = 1,
    IndentOutdent = 2,
    Outdent = 3,
};

struct LineCommentConfig;
struct CommentRule;
struct LanguageConfiguration;
struct IndentationRule;
struct FoldingMarkers;
struct FoldingRules;
struct OnEnterRule;
struct IDocComment;
struct IAutoClosingPair;
struct IAutoClosingPairConditional;
struct EnterAction;
struct CompleteEnterAction;
class StandardAutoClosingPairConditional;
class AutoClosingPairs;

// 对位 languageConfiguration.ts :13 interface LineCommentConfig
struct LineCommentConfig
{
    QString comment;
    std::optional<bool> noIndent;
};

// 对位 languageConfiguration.ts :28 interface CommentRule
struct CommentRule
{
    std::optional<std::any> lineComment;
    std::optional<std::any> blockComment;
};

// 对位 languageConfiguration.ts :44 interface LanguageConfiguration
struct LanguageConfiguration
{
    std::optional<std::any> comments;
    std::optional<std::vector<std::any>> brackets;
    std::optional<std::any> wordPattern;
    std::optional<std::any> indentationRules;
    std::optional<std::vector<std::any>> onEnterRules;
    std::optional<std::vector<std::any>> autoClosingPairs;
    std::optional<std::vector<std::any>> surroundingPairs;
    std::optional<std::vector<std::any>> colorizedBracketPairs;
    std::optional<QString> autoCloseBefore;
    std::optional<std::any> folding;
    std::optional<std::any> electricCharacterSupport;
    std::optional<std::any> docComment;
};

// 对位 languageConfiguration.ts :116 type ExplicitLanguageConfiguration
using ExplicitLanguageConfiguration = std::any;

// 对位 languageConfiguration.ts :121 interface IndentationRule
struct IndentationRule
{
    std::any decreaseIndentPattern;
    std::any increaseIndentPattern;
    std::optional<std::any> indentNextLinePattern;
    std::optional<std::any> unIndentedLinePattern;
};

// 对位 languageConfiguration.ts :146 interface FoldingMarkers
struct FoldingMarkers
{
    std::any start;
    std::any end;
};

// 对位 languageConfiguration.ts :154 interface FoldingRules
struct FoldingRules
{
    std::optional<bool> offSide;
    std::optional<std::any> markers;
};

// 对位 languageConfiguration.ts :172 interface OnEnterRule
struct OnEnterRule
{
    std::any beforeText;
    std::optional<std::any> afterText;
    std::optional<std::any> previousLineText;
    std::any action;
};

// 对位 languageConfiguration.ts :194 interface IDocComment
struct IDocComment
{
    QString open;
    std::optional<QString> close;
};

// 对位 languageConfiguration.ts :209 type CharacterPair
using CharacterPair = std::any;

// 对位 languageConfiguration.ts :211 interface IAutoClosingPair
struct IAutoClosingPair
{
    QString open;
    QString close;
};

// 对位 languageConfiguration.ts :216 interface IAutoClosingPairConditional
struct IAutoClosingPairConditional
{
    std::optional<std::vector<QString>> notIn;
    std::optional<std::any> beforeText;
};

// 对位 languageConfiguration.ts :248 interface EnterAction
struct EnterAction
{
    std::any indentAction;
    std::optional<QString> appendText;
    std::optional<double> removeText;
};

// 对位 languageConfiguration.ts :266 interface CompleteEnterAction
struct CompleteEnterAction
{
    std::any indentAction;
    QString appendText;
    double removeText;
    QString indentation;
};

// 对位 languageConfiguration.ts :288 class StandardAutoClosingPairConditional
class StandardAutoClosingPairConditional
{
public:
    QString open;
    QString close;
    std::any beforeText;
    bool inString;
    bool inComment;
    bool inRegEx;
    std::any neutralCharacter;
    std::any neutralCharacterSearched;
    std::any autoClosingPairsOpenByStart;
    std::any autoClosingPairsOpenByEnd;
    std::any autoClosingPairsCloseByStart;
    std::any autoClosingPairsCloseByEnd;
    std::any autoClosingPairsCloseSingleChar;
};

// 对位 languageConfiguration.ts :392 class AutoClosingPairs
class AutoClosingPairs
{
public:
    std::any autoClosingPairsOpenByStart;
    std::any autoClosingPairsOpenByEnd;
    std::any autoClosingPairsCloseByStart;
    std::any autoClosingPairsCloseByEnd;
    std::any autoClosingPairsCloseSingleChar;
};

} // namespace nextpilot::plotscope::editor::languageConfiguration
