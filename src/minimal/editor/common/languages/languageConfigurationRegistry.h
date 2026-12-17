// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/languageConfigurationRegistry.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::languageConfigurationRegistry {

struct ICommentsConfiguration;
struct ILanguageConfigurationService;
class LanguageConfigurationServiceChangeEvent;
class LanguageConfigurationService;
class ComposedLanguageConfiguration;
class LanguageConfigurationContribution;
class LanguageConfigurationChangeEvent;
class LanguageConfigurationRegistry;
class ResolvedLanguageConfiguration;

// 对位 languageConfigurationRegistry.ts :28 interface ICommentsConfiguration
struct ICommentsConfiguration
{
    std::optional<QString> lineCommentToken;
    std::optional<bool> lineCommentNoIndent;
    std::optional<QString> blockCommentStartToken;
    std::optional<QString> blockCommentEndToken;
};

// 对位 languageConfigurationRegistry.ts :35 interface ILanguageConfigurationService
struct ILanguageConfigurationService
{
    std::any serviceBrand;
    std::any onDidChange;
};

// 对位 languageConfigurationRegistry.ts :49 class LanguageConfigurationServiceChangeEvent
class LanguageConfigurationServiceChangeEvent
{
public:
    // 行为由对位基准承载
};

// 对位 languageConfigurationRegistry.ts :59 class LanguageConfigurationService
class LanguageConfigurationService
{
public:
    std::any serviceBrand;
    std::any leakWarningThreshold;
    std::any leakWarningName;
};

// 对位 languageConfigurationRegistry.ts :178 function getIndentationAtPosition
inline std::any getIndentationAtPosition() { return {}; }

// 对位 languageConfigurationRegistry.ts :187 class ComposedLanguageConfiguration
class ComposedLanguageConfiguration
{
public:
    std::vector<std::any> entries;
    double order;
    std::any resolved;
    std::any configuration;
    double priority;
};

// 对位 languageConfigurationRegistry.ts :275 class LanguageConfigurationContribution
class LanguageConfigurationContribution
{
public:
    std::any configuration;
    std::any priority;
    double order;
    std::any onDidChange;
    std::any brackets;
    std::any surroundingPairs;
    std::any colorizedBracketPairs;
    std::any folding;
    std::any offSide;
    std::any electricCharacter;
    std::any onEnterSupport;
    std::any comments;
    std::any characterPair;
    std::any wordDefinition;
    std::any indentRulesSupport;
    std::any indentationRules;
    std::any foldingRules;
    std::any bracketsNew;
    std::any languageId;
    std::any underlyingConfig;
    std::any autoIndent;
    std::any previousLineText;
    std::any beforeEnterText;
    QString afterEnterText;
    std::any conf;
};

// 对位 languageConfigurationRegistry.ts :292 class LanguageConfigurationChangeEvent
class LanguageConfigurationChangeEvent
{
public:
    // 行为由对位基准承载
};

// 对位 languageConfigurationRegistry.ts :296 class LanguageConfigurationRegistry
class LanguageConfigurationRegistry
{
public:
    std::any onDidChange;
    std::any brackets;
    std::any surroundingPairs;
    std::any colorizedBracketPairs;
    std::any folding;
    std::any offSide;
};

// 对位 languageConfigurationRegistry.ts :354 class ResolvedLanguageConfiguration
class ResolvedLanguageConfiguration
{
public:
    std::any brackets;
    std::any electricCharacter;
    std::any onEnterSupport;
    std::any comments;
    std::any characterPair;
    std::any wordDefinition;
    std::any indentRulesSupport;
    std::any indentationRules;
    std::any foldingRules;
    std::any bracketsNew;
    std::any languageId;
    std::any underlyingConfig;
    std::any autoIndent;
    std::any previousLineText;
    std::any beforeEnterText;
    QString afterEnterText;
    std::any conf;
};

} // namespace nextpilot::plotscope::editor::languageConfigurationRegistry
