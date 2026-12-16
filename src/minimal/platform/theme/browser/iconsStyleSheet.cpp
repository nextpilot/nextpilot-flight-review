#include "platform/theme/browser/iconsStyleSheet.h"

#include "platform/theme/common/themeService.h"

#include "base/browser/ui/themeIconRenderer.h"

namespace nextpilot::plotscope::workbench {

QIcon renderThemeIcon(const base::ThemeIcon &icon)
{
    IThemeService *theme = currentThemeService();
    if (!theme)
    {
        // 未装配（CLI / 测试）：不给颜色，渲染件返回原始图标，不做半吊子着色。
        return base::renderThemeIcon(icon, QColor());
    }
    const QString token = icon.color ? icon.color->id : QStringLiteral("foreground");
    return base::renderThemeIcon(icon, theme->color(token));
}

} // namespace nextpilot::plotscope::workbench
