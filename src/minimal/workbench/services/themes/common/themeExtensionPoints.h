#pragma once

// VSCode 主题深度契约（workbench/services/themes/common/workbenchThemeService.ts +
// themeExtensionPoints.ts + themeConfiguration.ts）的 C++ 1:1 对位。
//
// 四项主题深度项逐项核对（主题包注册表 / IColorTheme token 面 /
// colorCustomizations / icon theme）：
//   · IColorTheme token 面 —— platform/theme/common/colorUtils.h 的 IColorTheme +
//     ColorRegistry + WorkbenchThemeService::getColor/defines 已完整实现，非缺口；
//   · 其余三项 —— 本文件补齐契约，并接进 WorkbenchThemeService 与 IconRegistry。
//
// C++ 承载差异（合法例外，登记见 vscode-alignment.md §3.1）：
//   - JSON schema / 富文本描述 / marketplace 下载 → 无消费者不引入（内容可裁剪）。
//   - Color → QColor；IconDefinition → QIcon（Qt 值类型）。
//   - Promise → 同步返回；Event → foundation::Event / Qt 信号。

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "platform/theme/common/theme.h"
#include "platform/theme/common/themeService.h"

#include <QColor>
#include <QHash>
#include <QIcon>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <variant>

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

// 对位 platform/theme/common/themeService.ts:90 IFileIconTheme。
struct IFileIconTheme
{
    QString id;
    bool hasFileIcons = false;
    bool hasFolderIcons = false;
    bool hidesExplorerArrows = false;
};

// 对位 platform/theme/common/themeService.ts:96 IProductIconTheme。
// getIcon 的实现由 IconRegistry 提供（对位基准 getIcon(iconContribution)）。
struct IProductIconTheme
{
    QString id;
    std::optional<QString> description;
};

// 对位 themeExtensionPoints.ts 的主题包注册表（扩展 contributes.themes 注册的
// IThemeExtensionPoint 集合；进程级注册表由实例提供，对位模块级 Registry）。
class ThemeExtensionRegistry
{
public:
    static ThemeExtensionRegistry &instance();

    void registerTheme(const IThemeExtensionPoint &point);
    void deregisterTheme(const QString &id);
    QList<IThemeExtensionPoint> getThemes() const;
    std::optional<IThemeExtensionPoint> getTheme(const QString &id) const;
    foundation::Event<QString> onDidRegisterTheme() const { return m_onRegister.event(); }
    foundation::Event<QString> onDidDeregisterTheme() const { return m_onDeregister.event(); }

    ThemeExtensionRegistry(const ThemeExtensionRegistry &) = delete;
    ThemeExtensionRegistry &operator=(const ThemeExtensionRegistry &) = delete;

private:
    ThemeExtensionRegistry() = default;
    mutable foundation::Emitter<QString> m_onRegister;
    mutable foundation::Emitter<QString> m_onDeregister;
    QHash<QString, IThemeExtensionPoint> m_themes;
};

} // namespace nextpilot::plotscope::workbench
