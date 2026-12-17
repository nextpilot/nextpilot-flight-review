// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languages/language.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::language {

struct ILanguageExtensionPoint;
struct ILanguageSelection;
struct ILanguageNameIdPair;
struct ILanguageIcon;
struct ILanguageService;

// 对位 language.ts :12 const ILanguageService
inline const std::any ILanguageService{};

// 对位 language.ts :14 interface ILanguageExtensionPoint
struct ILanguageExtensionPoint
{
    QString id;
    std::optional<std::vector<QString>> extensions;
    std::optional<std::vector<QString>> filenames;
    std::optional<std::vector<QString>> filenamePatterns;
    std::optional<QString> firstLine;
    std::optional<std::vector<QString>> aliases;
    std::optional<std::vector<QString>> mimetypes;
    std::optional<std::any> configuration;
    std::optional<std::any> icon;
};

// 对位 language.ts :29 interface ILanguageSelection
struct ILanguageSelection
{
    QString languageId;
    std::any onDidChange;
};

// 对位 language.ts :34 interface ILanguageNameIdPair
struct ILanguageNameIdPair
{
    QString languageName;
    QString languageId;
};

// 对位 language.ts :39 interface ILanguageIcon
struct ILanguageIcon
{
    std::any light;
    std::any dark;
};

} // namespace nextpilot::plotscope::editor::language
