#include "platform/theme/common/theme.h"
#include "platform/theme/common/themeService.h"

#include "base/browser/ui/themeIconRenderer.h"

namespace nextpilot::plotscope::workbench {
namespace {
// 进程级当前主题服务：装配层登记，业务侧只读。单线程 UI 环境，无需加锁。
IThemeService *g_currentThemeService = nullptr;
} // namespace

IThemeService *currentThemeService() { return g_currentThemeService; }
void setCurrentThemeService(IThemeService *service) { g_currentThemeService = service; }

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

// theme.ts 的对位物现为 header-only 枚举/纯函数（ColorScheme/ThemeTypeSelector/isDark/isHighContrast）。
// 原自造 ThemeTokens 静态色表已删除：色表机制 1:1 迁移到 ColorRegistry + colors/* + IColorTheme.getColor。
