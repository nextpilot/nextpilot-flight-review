// 本文件对位 VSCode 1.148.0 src/vs/editor/common/common/monarch/monarchTypes.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::common_monarch_monarchTypes {

struct IMonarchLanguage;
struct IExpandedMonarchLanguageRule;
struct IExpandedMonarchLanguageAction;
struct IMonarchLanguageBracket;

// 对位 common/monarch/monarchTypes.ts :15 interface IMonarchLanguage
struct IMonarchLanguage
{
    std::any tokenizer;
    std::optional<bool> ignoreCase;
    std::optional<bool> unicode;
    std::optional<QString> defaultToken;
    std::optional<std::vector<std::any>> brackets;
    std::optional<QString> start;
    std::optional<QString> tokenPostfix;
    std::optional<bool> includeLF;
};

// 对位 common/monarch/monarchTypes.ts :60 type IShortMonarchLanguageRule1
using IShortMonarchLanguageRule1 = std::any;

// 对位 common/monarch/monarchTypes.ts :62 type IShortMonarchLanguageRule2
using IShortMonarchLanguageRule2 = std::any;

// 对位 common/monarch/monarchTypes.ts :64 interface IExpandedMonarchLanguageRule
struct IExpandedMonarchLanguageRule
{
    std::optional<std::any> regex;
    std::optional<std::any> action;
    std::optional<QString> include;
};

// 对位 common/monarch/monarchTypes.ts :80 type IMonarchLanguageRule
using IMonarchLanguageRule = std::any;

// 对位 common/monarch/monarchTypes.ts :89 type IShortMonarchLanguageAction
using IShortMonarchLanguageAction = QString;

// 对位 common/monarch/monarchTypes.ts :91 interface IExpandedMonarchLanguageAction
struct IExpandedMonarchLanguageAction
{
    std::optional<std::vector<std::any>> group;
    std::optional<std::any> cases;
    std::optional<QString> token;
    std::optional<QString> next;
    std::optional<QString> switchTo;
    std::optional<double> goBack;
    std::optional<QString> bracket;
    std::optional<QString> nextEmbedded;
    std::optional<QString> log;
};

// 对位 common/monarch/monarchTypes.ts :130 type IMonarchLanguageAction
using IMonarchLanguageAction = std::vector<std::any>;

// 对位 common/monarch/monarchTypes.ts :135 interface IMonarchLanguageBracket
struct IMonarchLanguageBracket
{
    QString open;
    QString close;
    QString token;
};

} // namespace nextpilot::plotscope::editor::common_monarch_monarchTypes
