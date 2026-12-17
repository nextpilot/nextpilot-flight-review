// 本文件对位 VSCode 1.148.0 src/vs/editor/common/services/languagesAssociations.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::languagesAssociations {

struct ILanguageAssociation;
struct ILanguageAssociationItem;
struct IdAndMime;

// 对位 languagesAssociations.ts :15 interface ILanguageAssociation
struct ILanguageAssociation
{
    QString id;
    QString mime;
    std::optional<QString> filename;
    std::optional<QString> extension;
    std::optional<QString> filepattern;
    std::optional<std::any> firstline;
};

// 对位 languagesAssociations.ts :24 interface ILanguageAssociationItem
struct ILanguageAssociationItem
{
    bool userConfigured;
    std::optional<std::any> filepatternParsed;
    std::optional<bool> filepatternOnPath;
};

// 对位 languagesAssociations.ts :39 function registerPlatformLanguageAssociation
inline std::any registerPlatformLanguageAssociation() { return {}; }

// 对位 languagesAssociations.ts :48 function registerConfiguredLanguageAssociation
inline std::any registerConfiguredLanguageAssociation() { return {}; }

// 对位 languagesAssociations.ts :106 function clearPlatformLanguageAssociations
inline std::any clearPlatformLanguageAssociations() { return {}; }

// 对位 languagesAssociations.ts :114 function clearConfiguredLanguageAssociations
inline std::any clearConfiguredLanguageAssociations() { return {}; }

// 对位 languagesAssociations.ts :119 interface IdAndMime
struct IdAndMime
{
    QString id;
    QString mime;
};

// 对位 languagesAssociations.ts :128 function getMimeTypes
inline std::any getMimeTypes() { return {}; }

// 对位 languagesAssociations.ts :135 function getLanguageIds
inline std::any getLanguageIds() { return {}; }

} // namespace nextpilot::plotscope::editor::languagesAssociations
