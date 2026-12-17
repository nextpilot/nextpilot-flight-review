#pragma once

// VSCode 主题深度契约（workbench/services/themes/common/workbenchThemeService.ts +
// themeExtensionPoints.ts + themeConfiguration.ts）的 C++ 1:1 对位。
//
// 四项主题深度项逐项核对（主题包注册表 / IColorTheme token 面 /
// colorCustomizations / icon theme）：
//   · IColorTheme token 面 —— platform/theme/common/themeService.h 的 IColorTheme（唯一声明，
//     对位 themeService.ts:43）+ ColorRegistry + WorkbenchThemeService::getColor/defines 已实现；
//     getTokenStyleMetadata 本仓无语义高亮来源，如实返回空；
//   · 其余三项 —— 本文件补齐契约，并接进 WorkbenchThemeService 与 IconRegistry。
//
// C++ 承载差异（合法例外，登记）：
//   - JSON schema / 富文本描述 / marketplace 下载 → 无消费者不引入（内容可裁剪）。
//   - Color → QColor；IconDefinition → QIcon（Qt 值类型）。
//   - Promise → 同步返回；Event → foundation::Event / Qt 信号。

#include "base/common/event.h"
#include "base/common/lifecycle.h"
#include "platform/theme/common/theme.h"
#include "platform/theme/common/themeService.h"
#include "workbench/services/themes/common/workbenchThemeService.h" // 主题契约族归位转发

#include <QColor>
#include <QHash>
#include <QIcon>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>
#include <variant>

namespace nextpilot::plotscope::workbench {

// ThemeSettings / IThemeExtensionPoint / IWorkbenchColorTheme / IColorCustomizations /
// ITokenColorCustomizations 归位基准 workbenchThemeService.ts（common/workbenchThemeService.h，
// 本文件 include 转发）；本文件只承载 themeExtensionPoints.ts 的主题包注册表实现。

// IFileIconTheme / IProductIconTheme 已归位到 platform/theme/common/themeService.h
// （基准归属文件），本文件经 include 链可见，不重复定义。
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
