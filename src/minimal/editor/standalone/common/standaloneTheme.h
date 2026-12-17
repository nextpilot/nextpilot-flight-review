// 本文件对位 VSCode 1.148.0 src/vs/editor/common/common/standaloneTheme.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::common_standaloneTheme {

struct IStandaloneThemeData;
struct IStandaloneTheme;
struct IStandaloneThemeService;

// 对位 common/standaloneTheme.ts :11 const IStandaloneThemeService
inline const std::any IStandaloneThemeService{};

// 对位 common/standaloneTheme.ts :13 type BuiltinTheme
using BuiltinTheme = QString;

// 对位 common/standaloneTheme.ts :14 type IColors
using IColors = std::any;

// 对位 common/standaloneTheme.ts :16 interface IStandaloneThemeData
struct IStandaloneThemeData
{
    std::any base;
    bool inherit;
    std::vector<std::any> rules;
    std::optional<std::vector<QString>> encodedTokensColors;
    std::any colors;
};

// 对位 common/standaloneTheme.ts :24 interface IStandaloneTheme
struct IStandaloneTheme
{
    std::any tokenTheme;
    QString themeName;
};

} // namespace nextpilot::plotscope::editor::common_standaloneTheme
