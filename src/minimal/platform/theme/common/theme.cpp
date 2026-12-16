#include "platform/theme/common/theme.h"
#include "platform/theme/common/themeService.h"

namespace nextpilot::plotscope::workbench {
namespace {
// 进程级当前主题服务：装配层登记，业务侧只读。单线程 UI 环境，无需加锁。
IThemeService *g_currentThemeService = nullptr;
} // namespace

IThemeService *currentThemeService() { return g_currentThemeService; }
void setCurrentThemeService(IThemeService *service) { g_currentThemeService = service; }


} // namespace nextpilot::plotscope::workbench

// theme.ts 的对位物现为 header-only 枚举/纯函数（ColorScheme/ThemeTypeSelector/isDark/isHighContrast）。
// 色表机制 1:1 落在 ColorRegistry + colors/* + IColorTheme.getColor。
