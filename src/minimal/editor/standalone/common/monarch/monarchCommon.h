// 本文件对位 VSCode 1.148.0 src/vs/editor/common/common/monarch/monarchCommon.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::common_monarch_monarchCommon {

// 对位 common/monarch/monarchCommon.ts :19 const enum MonarchBracket
enum class MonarchBracket
{
    None = 0,
    Open = 1,
    Close = -1,
};

struct ILexerMin;
struct ILexer;
struct IBracket;
struct IRule;
struct IAction;
struct IBranch;

// 对位 common/monarch/monarchCommon.ts :25 interface ILexerMin
struct ILexerMin
{
    QString languageId;
    bool includeLF;
    bool noThrow;
    bool ignoreCase;
    bool unicode;
    bool usesEmbedded;
    QString defaultToken;
    std::any stateNames;
};

// 对位 common/monarch/monarchCommon.ts :37 interface ILexer
struct ILexer
{
    double maxStack;
    std::any start;
    bool ignoreCase;
    bool unicode;
    QString tokenPostfix;
    std::any tokenizer;
    std::vector<std::any> brackets;
};

// 对位 common/monarch/monarchCommon.ts :48 interface IBracket
struct IBracket
{
    QString token;
    QString open;
    QString close;
};

// 对位 common/monarch/monarchCommon.ts :54 type FuzzyAction
using FuzzyAction = std::any;

// 对位 common/monarch/monarchCommon.ts :56 function isFuzzyActionArr
inline std::any isFuzzyActionArr() { return {}; }

// 对位 common/monarch/monarchCommon.ts :60 function isFuzzyAction
inline std::any isFuzzyAction() { return {}; }

// 对位 common/monarch/monarchCommon.ts :64 function isString
inline std::any isString() { return {}; }

// 对位 common/monarch/monarchCommon.ts :68 function isIAction
inline std::any isIAction() { return {}; }

// 对位 common/monarch/monarchCommon.ts :72 interface IRule
struct IRule
{
    std::any action;
    bool matchOnlyAtLineStart;
    QString name;
};

// 对位 common/monarch/monarchCommon.ts :79 interface IAction
struct IAction
{
    std::optional<std::vector<std::any>> group;
    std::optional<bool> hasEmbeddedEndInCases;
    std::optional<std::function<void()>> test;
    std::optional<QString> token;
    std::optional<bool> tokenSubst;
    std::optional<QString> next;
    std::optional<QString> nextEmbedded;
    std::optional<std::any> bracket;
    std::optional<QString> log;
    std::optional<QString> switchTo;
    std::optional<double> goBack;
    std::optional<std::vector<std::function<void()>>> transform;
    QString name;
    std::any value;
};

// 对位 common/monarch/monarchCommon.ts :99 interface IBranch
struct IBranch
{
    QString name;
    std::any value;
    std::optional<std::function<void()>> test;
};

// 对位 common/monarch/monarchCommon.ts :110 function empty
inline std::any empty() { return {}; }

// 对位 common/monarch/monarchCommon.ts :117 function fixCase
inline std::any fixCase() { return {}; }

// 对位 common/monarch/monarchCommon.ts :124 function sanitize
inline std::any sanitize() { return {}; }

// 对位 common/monarch/monarchCommon.ts :133 function log
inline std::any log() { return {}; }

// 对位 common/monarch/monarchCommon.ts :139 function createError
inline std::any createError() { return {}; }

// 对位 common/monarch/monarchCommon.ts :154 function substituteMatches
inline std::any substituteMatches() { return {}; }

// 对位 common/monarch/monarchCommon.ts :186 function substituteMatchesRe
inline std::any substituteMatchesRe() { return {}; }

// 对位 common/monarch/monarchCommon.ts :204 function findRules
inline std::any findRules() { return {}; }

// 对位 common/monarch/monarchCommon.ts :227 function stateExists
inline std::any stateExists() { return {}; }

} // namespace nextpilot::plotscope::editor::common_monarch_monarchCommon
