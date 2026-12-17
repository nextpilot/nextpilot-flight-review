// 本文件对位 VSCode 1.148.0 src/vs/editor/common/languageSelector.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::languageSelector {

struct LanguageFilter;

// 对位 languageSelector.ts :10 interface LanguageFilter
struct LanguageFilter
{
    std::optional<QString> language;
    std::optional<QString> scheme;
    std::optional<std::any> pattern;
    std::optional<QString> notebookType;
    std::optional<bool> hasAccessToAllModels;
    std::optional<bool> exclusive;
    std::optional<bool> isBuiltin;
};

// 对位 languageSelector.ts :27 type LanguageSelector
using LanguageSelector = std::any;

// 对位 languageSelector.ts :29 function score
inline std::any score() { return {}; }

// 对位 languageSelector.ts :136 function targetsNotebooks
inline std::any targetsNotebooks() { return {}; }

// 对位 languageSelector.ts :146 function selectLanguageIds
inline std::any selectLanguageIds() { return {}; }

} // namespace nextpilot::plotscope::editor::languageSelector
