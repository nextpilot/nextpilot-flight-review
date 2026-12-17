// 本文件对位 VSCode 1.148.0 src/vs/editor/common/common/monarch/monarchLexer.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::common_monarch_monarchLexer {

class MonarchStackElementFactory;
class MonarchStackElement;
class EmbeddedLanguageData;
class MonarchLineStateFactory;
class MonarchLineState;
struct IMonarchTokensCollector;
class MonarchClassicTokensCollector;
class MonarchModernTokensCollector;
class MonarchTokenizer;

// 对位 common/monarch/monarchLexer.ts :26 class MonarchStackElementFactory
class MonarchStackElementFactory
{
public:
    double maxCacheDepth;
    std::any entries;
    std::any parent;
    QString state;
    double depth;
    QString languageId;
    std::any stack;
    std::any embeddedLanguageData;
    std::vector<std::any> tokens;
    std::any lastTokenType;
    std::any lastTokenLanguage;
    std::any languageService;
    std::any theme;
    std::any prependTokens;
    std::any currentLanguageId;
    double lastTokenMetadata;
    std::any standaloneThemeService;
    std::any lexer;
    std::any embeddedLanguages;
    std::any embeddedLoaded;
    double maxTokenizationLineLength;
    std::any overrideIdentifier;
    std::any loaded;
    std::any promise;
    std::vector<QString> matches;
    std::any rule;
    std::vector<std::any> groups;
    std::any action;
    std::any matched;
};

// 对位 common/monarch/monarchLexer.ts :62 class MonarchStackElement
class MonarchStackElement
{
public:
    std::any parent;
    QString state;
    double depth;
};

// 对位 common/monarch/monarchLexer.ts :128 class EmbeddedLanguageData
class EmbeddedLanguageData
{
public:
    QString languageId;
    std::any state;
    double maxCacheDepth;
    std::any entries;
    std::any stack;
    std::any embeddedLanguageData;
    std::vector<std::any> tokens;
    std::any lastTokenType;
    std::any lastTokenLanguage;
    std::any languageService;
    std::any theme;
    std::any prependTokens;
    std::any currentLanguageId;
    double lastTokenMetadata;
    std::any standaloneThemeService;
    std::any lexer;
    std::any embeddedLanguages;
    std::any embeddedLoaded;
    double maxTokenizationLineLength;
    std::any overrideIdentifier;
    std::any loaded;
    std::any promise;
    std::vector<QString> matches;
    std::any rule;
    std::vector<std::any> groups;
    std::any action;
    std::any matched;
};

// 对位 common/monarch/monarchLexer.ts :157 class MonarchLineStateFactory
class MonarchLineStateFactory
{
public:
    double maxCacheDepth;
    std::any entries;
    std::any stack;
    std::any embeddedLanguageData;
    std::vector<std::any> tokens;
    std::any languageId;
    std::any lastTokenType;
    std::any lastTokenLanguage;
    std::any languageService;
    std::any theme;
    std::any prependTokens;
    std::any currentLanguageId;
    double lastTokenMetadata;
    std::any standaloneThemeService;
    std::any lexer;
    std::any embeddedLanguages;
    std::any embeddedLoaded;
    double maxTokenizationLineLength;
    std::any overrideIdentifier;
    std::any loaded;
    std::any promise;
    std::vector<QString> matches;
    std::any rule;
    std::vector<std::any> groups;
    std::any action;
    std::any matched;
};

// 对位 common/monarch/monarchLexer.ts :193 class MonarchLineState
class MonarchLineState
{
public:
    std::any stack;
    std::any embeddedLanguageData;
    std::vector<std::any> tokens;
    std::any languageId;
    std::any lastTokenType;
    std::any lastTokenLanguage;
    std::any languageService;
    std::any theme;
    std::any prependTokens;
    std::any currentLanguageId;
    double lastTokenMetadata;
    std::any standaloneThemeService;
    std::any lexer;
    std::any embeddedLanguages;
    std::any embeddedLoaded;
    double maxTokenizationLineLength;
    std::any overrideIdentifier;
    std::any loaded;
    std::any promise;
    std::vector<QString> matches;
    std::any rule;
    std::vector<std::any> groups;
    std::any action;
    std::any matched;
};

// 对位 common/monarch/monarchLexer.ts :232 interface IMonarchTokensCollector
struct IMonarchTokensCollector
{
};

// 对位 common/monarch/monarchLexer.ts :238 class MonarchClassicTokensCollector
class MonarchClassicTokensCollector
{
public:
    std::vector<std::any> tokens;
    std::any languageId;
    std::any lastTokenType;
    std::any lastTokenLanguage;
};

// 对位 common/monarch/monarchLexer.ts :295 class MonarchModernTokensCollector
class MonarchModernTokensCollector
{
public:
    std::any languageService;
    std::any theme;
    std::any prependTokens;
    std::vector<double> tokens;
    std::any currentLanguageId;
    double lastTokenMetadata;
};

// 对位 common/monarch/monarchLexer.ts :389 type ILoadStatus
using ILoadStatus = std::any;

// 对位 common/monarch/monarchLexer.ts :391 class MonarchTokenizer
class MonarchTokenizer
{
public:
    std::any languageService;
    std::any standaloneThemeService;
    QString languageId;
    std::any lexer;
    std::any embeddedLanguages;
    std::any embeddedLoaded;
    double maxTokenizationLineLength;
    std::any overrideIdentifier;
    std::any loaded;
    std::any promise;
    std::vector<QString> matches;
    std::any rule;
    std::vector<std::any> groups;
    std::any action;
    std::any matched;
};

} // namespace nextpilot::plotscope::editor::common_monarch_monarchLexer
