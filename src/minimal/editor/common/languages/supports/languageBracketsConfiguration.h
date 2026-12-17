// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/supports/languageBracketsConfiguration.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::supports_languageBracketsConfiguration {

class LanguageBracketsConfiguration;
class BracketKindBase;
class OpeningBracketKind;
class ClosingBracketKind;

// 对位 supports/languageBracketsConfiguration.ts :15 class LanguageBracketsConfiguration
class LanguageBracketsConfiguration
{
public:
    std::any openingBrackets;
    std::any closingBrackets;
    std::any languageId;
    std::any config;
    std::any info;
    std::any bracketText;
    std::any openedBrackets;
    std::any openingColorizedBrackets;
};

// 对位 supports/languageBracketsConfiguration.ts :107 type BracketKind
using BracketKind = std::any;

// 对位 supports/languageBracketsConfiguration.ts :109 class BracketKindBase
class BracketKindBase
{
public:
    std::any config;
    std::any bracketText;
};

// 对位 supports/languageBracketsConfiguration.ts :120 class OpeningBracketKind
class OpeningBracketKind
{
public:
    std::any config;
    std::any bracketText;
    std::any openedBrackets;
};

// 对位 supports/languageBracketsConfiguration.ts :132 class ClosingBracketKind
class ClosingBracketKind
{
public:
    std::any config;
    std::any bracketText;
    std::any openingBrackets;
    std::any openingColorizedBrackets;
};

} // namespace nextpilot::plotscope::editor::supports_languageBracketsConfiguration
