// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/standaloneThemeService.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_standaloneThemeService {

class StandaloneTheme;
class StandaloneThemeService;

// 对位 browser/standaloneThemeService.ts :25 const VS_LIGHT_THEME_NAME
inline const std::any VS_LIGHT_THEME_NAME{};

// 对位 browser/standaloneThemeService.ts :26 const VS_DARK_THEME_NAME
inline const std::any VS_DARK_THEME_NAME{};

// 对位 browser/standaloneThemeService.ts :27 const HC_BLACK_THEME_NAME
inline const std::any HC_BLACK_THEME_NAME{};

// 对位 browser/standaloneThemeService.ts :28 const HC_LIGHT_THEME_NAME
inline const std::any HC_LIGHT_THEME_NAME{};

// 对位 browser/standaloneThemeService.ts :33 class StandaloneTheme
class StandaloneTheme
{
public:
    QString id;
    QString themeName;
    std::any themeData;
    std::any colors;
    std::any defaultColors;
    std::any tokenTheme;
    std::any default_;
    std::any foreground;
    std::any italic;
    std::any bold;
    std::any underline;
    std::any strikethrough;
    std::any environment;
    std::any knownThemes;
    bool autoDetectHighContrast;
    QString codiconCSS;
    QString themeCSS;
    QString allCSS;
    std::any globalStyleElement;
    std::vector<std::any> styleElements;
    std::any colorMapOverride;
    std::function<void()> dispose;
    std::function<void()> addRule;
    std::any hasFileIcons;
    std::any hasFolderIcons;
    std::any hidesExplorerArrows;
};

// 对位 browser/standaloneThemeService.ts :216 class StandaloneThemeService
class StandaloneThemeService
{
public:
    std::any environment;
    std::any knownThemes;
    bool autoDetectHighContrast;
    QString codiconCSS;
    QString themeCSS;
    QString allCSS;
    std::any globalStyleElement;
    std::vector<std::any> styleElements;
    std::any colorMapOverride;
    std::function<void()> dispose;
    std::function<void()> addRule;
    std::any hasFileIcons;
    std::any hasFolderIcons;
    std::any hidesExplorerArrows;
};

} // namespace nextpilot::plotscope::editor::browser_standaloneThemeService
