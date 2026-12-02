#pragma once

// 主题服务（VSCode `IThemeService` 对位）：主题标识用 string，服务面收当前主题、
// 切换、变更事件与 token 取色；进程级静态状态不在这里。
//
// 主题 id 沿用 VSCode `IWorkbenchTheme.id` 的口径（`light` / `dark`），不把
// `ThemeService::Theme` 实现枚举泄漏到 common 接口。

#include <QColor>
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
    // 按 id 切换主题；实现负责持久化与 palette 应用。
    virtual void setTheme(const QString &id) = 0;
    // 当前主题下的语义 token 实色；未登记 token 返回哨兵色。
    virtual QColor color(const QString &token) const = 0;
    // 主题变更订阅；返回连接用于断开（VSCode `onDidChangeTheme` 对位）。
    virtual QMetaObject::Connection onDidChangeTheme(std::function<void(const QString &themeId)> listener) = 0;
};

} // namespace nextpilot::plotscope::workbench
