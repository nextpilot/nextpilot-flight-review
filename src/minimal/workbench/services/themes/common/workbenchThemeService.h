#pragma once

// workbench 层主题服务（VSCode `IWorkbenchThemeService` 对位，位于
// `vs/workbench/services/themes/common/workbenchThemeService.ts`）：继承 platform 的
// `IThemeService` 读回面，补上主题切换方法。切换属于 workbench 职责（负责持久化与
// palette 应用），所以不放在 platform 接口里。
//
// 基准 workbenchThemeService.ts 的顶层契约族（ThemeSettings / IThemeExtensionPoint /
// IWorkbenchColorTheme / IColorCustomizations / ITokenColorCustomizations）一律落在本文件；
// themeExtensionPoints.h 只留主题包注册表实现，经 include 本文件消费这些契约。

#include "platform/theme/common/theme.h"
#include "platform/theme/common/themeService.h"

#include <QColor>
#include <QHash>
#include <QString>

#include <optional>

namespace nextpilot::plotscope::workbench {

// 对位 workbenchThemeService.ts:24 ThemeSettings（设置键；本仓 config 键沿用点号字面）。
struct ThemeSettings
{
    static constexpr const char *COLOR_THEME = "workbench.colorTheme";
    static constexpr const char *FILE_ICON_THEME = "workbench.iconTheme";
    static constexpr const char *PRODUCT_ICON_THEME = "workbench.productIconTheme";
    static constexpr const char *COLOR_CUSTOMIZATIONS = "workbench.colorCustomizations";
    static constexpr const char *TOKEN_COLOR_CUSTOMIZATIONS = "editor.tokenColorCustomizations";
};

// 对位 workbenchThemeService.ts:540 IThemeExtensionPoint（扩展 contributes.themes 声明）。
struct IThemeExtensionPoint
{
    QString id;
    std::optional<QString> label;
    std::optional<QString> description;
    QString path; // 主题包文件路径（本仓承载：JSON/QSS 路径）
    std::optional<theme::ThemeTypeSelector> uiTheme;
    bool watch = false; // 对位 _watch
};

// 对位 workbenchThemeService.ts:375 IWorkbenchColorTheme 的 C++ 承载（主题包实例）。
struct IWorkbenchColorTheme
{
    QString id; // settingsId
    QString label;
    theme::ColorScheme type = theme::ColorScheme::LIGHT;
    QHash<QString, QColor> colors; // token → 覆盖色（对位 tokenColors 解析结果）
};

// 对位 workbenchThemeService.ts:428 IColorCustomizations。
// 键为 colorId，值为 hex 串；支持 "[themeLabel]" 作用域键（本仓以 "scope|colorId" 承载）。
using IColorCustomizations = QHash<QString, QString>;

// 对位 workbenchThemeService.ts:445 ITokenColorCustomizations 的简化承载：
// 键为 token 分类（comments/strings/...），值为 foreground hex。
using ITokenColorCustomizations = QHash<QString, QString>;

class IWorkbenchThemeService : public IThemeService
{
public:
    ~IWorkbenchThemeService() override = default;

    // 按 id 切换主题；实现负责持久化与 palette 应用。
    virtual void setTheme(const QString &id) = 0;
};

} // namespace nextpilot::plotscope::workbench
