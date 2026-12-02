#pragma once

// workbench 层主题服务（VSCode `IWorkbenchThemeService` 对位，位于
// `vs/workbench/services/themes/common/workbenchThemeService.ts`）：继承 platform 的
// `IThemeService` 读回面，补上主题切换方法。切换属于 workbench 职责（负责持久化与
// palette 应用），所以不放在 platform 接口里。

#include "platform/theme/common/IThemeService.h"

namespace nextpilot::plotscope::workbench {

class IWorkbenchThemeService : public IThemeService
{
public:
    ~IWorkbenchThemeService() override = default;

    // 按 id 切换主题；实现负责持久化与 palette 应用。
    virtual void setTheme(const QString &id) = 0;
};

} // namespace nextpilot::plotscope::workbench
