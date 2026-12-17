// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/languagesRegistry.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::languagesRegistry {

struct IResolvedLanguage;
class LanguageIdCodec;
class LanguagesRegistry;

// 对位 languagesRegistry.ts :21 interface IResolvedLanguage
struct IResolvedLanguage
{
    QString identifier;
    std::any name;
    std::vector<QString> mimetypes;
    std::vector<QString> aliases;
    std::vector<QString> extensions;
    std::vector<QString> filenames;
    std::vector<std::any> configurationFiles;
    std::vector<std::any> icons;
};

// 对位 languagesRegistry.ts :32 class LanguageIdCodec
class LanguageIdCodec
{
public:
    double nextLanguageId;
    std::vector<std::any> languageIdToLanguage;
};

// 对位 languagesRegistry.ts :66 class LanguagesRegistry
class LanguagesRegistry
{
public:
    std::any onDidChange;
    bool warnOnOverwrite;
    std::any languageIdCodec;
    std::vector<std::any> dynamicLanguages;
    std::any languages;
    std::any mimeTypesMap;
    std::any nameMap;
    std::any lowercaseNameMap;
    std::any identifier;
    std::any name;
    std::any mimetypes;
    std::any aliases;
    std::any extensions;
    std::any filenames;
    std::any configurationFiles;
    std::vector<std::any> icons;
    std::any languageName;
    std::any languageId;
};

} // namespace nextpilot::plotscope::editor::languagesRegistry
