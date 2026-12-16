#pragma once

// 主题服务读回面（VSCode `IThemeService` 对位，位于 `vs/platform/theme/common/themeService.ts`）：
// 只收当前主题、token 取色、变更订阅，**不含切换方法**——VSCode platform 层主题接口无
// `setTheme`，切换属于 workbench 层（`IWorkbenchThemeService`）。进程级静态状态不在这里。
//
// 主题 id 沿用 VSCode `IWorkbenchTheme.id` 的口径（`light` / `dark`），不把
// `WorkbenchThemeService::Theme` 实现枚举泄漏到 common 接口。

#include <QColor>
#include <QIcon>
#include "base/common/themables.h"
#include "platform/instantiation/common/instantiation.h"
#include <QMetaObject>
#include <QString>

#include <functional>

namespace nextpilot::plotscope::workbench {

class IThemeService
{
public:
    virtual ~IThemeService() = default;

    // 当前主题 id。
    virtual QString currentTheme() const = 0;
    // 当前主题下的语义 token 实色；未登记 token 返回哨兵色。
    virtual QColor color(const QString &token) const = 0;
    // 主题变更订阅；返回连接用于断开（VSCode `onDidChangeTheme` 对位）。
    virtual QMetaObject::Connection onDidChangeTheme(std::function<void(const QString &themeId)> listener) = 0;
};

// 进程级当前主题服务指针：装配层（workbench）在构造/析构时登记，业务侧只读回。
// 这是 Qt 侧的服务定位器——VSCode 靠环境注入的服务容器，无全局访问点；本仓业务模块
// （src/contrib）不链接外壳主题库，必须有这条只读通道，才能在未装配时优雅降级
// （plotscope-cli 不建 UI，取到 nullptr，调用方回退到无着色图标）。
IThemeService *currentThemeService();
void setCurrentThemeService(IThemeService *service);

// 按 ThemeIcon 的 color token 取色并渲染成 QIcon：颜色来自当前主题服务，渲染走
// base/browser 的 Qt 适配特例（VSCode 由 CSS currentColor 完成）。
// 未装配主题服务（CLI）时返回不带着色的原始图标。
QIcon renderThemeIcon(const base::ThemeIcon &icon);

// `theme.tokens.readback` 无任何注册点、实现类缺失，是一条永远走不到的死链。
// 主题切换/扩展 token 注入一律走 VSCode 原生机制：IThemeService / IWorkbenchThemeService
// （setTheme/toggle/color/onDidChangeTheme）+ WorkbenchThemeService 的
// registerExtensionTokens/registerExtensionColors（扩展 contributes 灌入路径）。

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<::nextpilot::plotscope::workbench::IThemeService>
    ThemeService{"themeService"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
