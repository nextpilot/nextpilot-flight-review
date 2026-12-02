#pragma once

#include "platform/configuration/common/ConfigurationService.h"
#include "workbench/services/themes/common/IWorkbenchThemeService.h"
#include "base/common/Result.h"
#include "workbench/common/contributions/Contribution.h"
#include "workbench/common/contributions/ContributionParser.h"

#include <QColor>
#include <QMap>
#include <QObject>
#include <QPalette>
#include <QString>

namespace nextpilot::plotscope::workbench {

// 主题管理：语义 token -> 双主题色值 -> QSS，一条链收口。
//
// 边界（契约 D6 / c6）：
//   · **纯 token 层在 platform/theme/common**（ThemeTokens）：双主题色表、纯取色函数、
//     系列分类色与可读性适配——无状态、无 Widgets，只依赖 QtGui 值类型。
//   · **本类留在 workbench**：当前主题状态与 Settings 持久化、扩展包兜底色、
//     QSS/palette 生成、themeChanged 信号与 theme.* 意图认领；静态取色入口
//     仅作委托转发，供既有调用方按原口径取色。
//
// 设计：
//   · **token 化**：颜色以语义 token 表达（text / textDim / accent ...），
//     十六进制色值只在 platform/theme/common 的 ThemeTokens 出现一次；
//     视图代码一律 WorkbenchThemeService::color(token) / styleSheet()，符合根 AGENTS §12.1。
//   · **不认识第三方**：WorkbenchThemeService 只产出 token/色/QSS 并发 themeChanged；
//     SARibbon / ADS 的换肤由绑定器订阅 themeChanged 自己套用（ARCHITECTURE §7：
//     只有绑定器知道 SARibbon/ADS）。于是 core/host 与 GUI 第三方都不污染。
//   · **走命令**：theme.set / theme.toggle / theme.get 由 Workbench 注册命令，
//     与 CLI/脚本同一条命令路径；本类只提供纯操作。
class WorkbenchThemeService final : public QObject, public IWorkbenchThemeService
{
    Q_OBJECT
public:
    enum class Theme
    {
        Light,
        Dark
    };
    Q_ENUM(Theme)

    explicit WorkbenchThemeService(nextpilot::plotscope::configuration::ConfigurationService &settings,
                                   QObject *parent = nullptr);
    ~WorkbenchThemeService() override;

    // --- IWorkbenchThemeService（继承 IThemeService 读回面）---
    QString currentTheme() const override;
    void setTheme(const QString &id) override;
    QColor color(const QString &token) const override;
    QMetaObject::Connection onDidChangeTheme(std::function<void(const QString &themeId)> listener) override;

    // --- 当前主题状态 ---
    Theme current() const { return m_current; }
    QString currentName() const;

    // 扩展包声明的语义色（ThemeTokenSpec）：表里没有的 token 才用它，
    // 于是内置色永远优先、包色不会覆盖产品外观。fallback 非法时按洋红处理，
    // 与"未知 token"一致——不能悄悄退化成黑/白。
    void setExtensionTokens(const QList<nextpilot::plotscope::workbench::ThemeTokenSpec> &tokens);
    // 按声明者登记/撤销语义色（扩展加载/卸载路径）。同一 owner 重复登记覆盖；
    // 撤销后重算合并表，内置色仍优先。
    void registerExtensionTokens(const QString &owner,
                                 const QList<nextpilot::plotscope::workbench::ThemeTokenSpec> &tokens);
    void unregisterExtensionTokens(const QString &owner);
    // 按声明者登记/撤销 manifest `contributes.colors`（dark/light 双值）。
    void registerExtensionColors(const QString &owner,
                                 const QList<nextpilot::plotscope::workbench::ContributedColor> &colors);
    void unregisterExtensionColors(const QString &owner);
    void setTheme(Theme theme);
    void toggle();

    // 把当前主题完整应用一遍（全局 QSS + 发 themeChanged 让 ribbon 跟上）。
    // 启动时调用：把 settings 里读到的初始值真正落到界面上。
    void applyCurrent();

    // --- token 取色（§12.1：UI 颜色的唯一来源）---
    // 当前主题（含扩展包兜底色）见上方 IWorkbenchThemeService::color。
    // 以下三个静态入口委托 theme::ThemeTokens（纯函数，可测试）。
    static QColor color(Theme theme, const QString &token); // 指定主题
    static QColor seriesColor(int index, Theme theme);      // 数据语义色集中定义
    static QColor adaptColor(const QColor &c, Theme theme); // 按主题微调色，保证可读

    // --- 进程级当前主题（供 delegate 绘制时取色）---
    //
    // 过渡兼容：业务绘制委托仍按静态入口取色。静态入口只转发到当前实例，
    // 主题与扩展 token 状态本身只存在实例里（不再有进程级静态表）。
    static Theme activeTheme();
    static QColor themeColor(const QString &token);
    // 解析后的语义色：内置表优先，未命中查模块/包声明的扩展 token 兜底色。
    // 供上层绘制代码（如 AxesView）把 token 实色推给下层绘图库（验收 8 消费面）。
    static QColor resolvedColor(const QString &token);

    // --- QSS 生成 ---
    // 全局样式（QApplication::setStyleSheet）。QSS 模板中的颜色全部来自 token。
    QString styleSheet() const;
    // 与 QSS 配套的调色板：SARibbon 内部、画布等吃 palette 的控件靠它换肤。
    // 所有颜色同样来自 token，不含硬编码。
    QPalette palette() const;
    // 运行时内联样式：把 QSS 片段里的 $(token) 占位符替换成当前主题的实色。
    // §12.1：内联样式必须当场 map，不能依赖启动扫描（后加的控件才不会残留旧主题色）。
    QString mapStyleSheet(const QString &fragment) const;

    // app/theme 在 settings 中的键（app 作用域，跨工作区）。
    static constexpr const char *kThemeKey = "app/theme";

Q_SIGNALS:
    void themeChanged(nextpilot::plotscope::workbench::WorkbenchThemeService::Theme theme);

private:
    void apply();         // 应用全局 QSS 到 QApplication
    void persist() const; // 写 settings
    Theme load() const;   // 从 settings 读，缺省 Light
    void rebuildExtensionTokens();
    void rebuildExtensionColors();

    nextpilot::plotscope::configuration::ConfigurationService &m_settings;
    Theme m_current = Theme::Light;
    QHash<QString, QColor> m_extTokens;
    QList<nextpilot::plotscope::workbench::ThemeTokenSpec> m_baseExtTokens;
    QMap<QString, QList<nextpilot::plotscope::workbench::ThemeTokenSpec>> m_ownerExtTokens;
    QMap<QString, QList<nextpilot::plotscope::workbench::ContributedColor>> m_ownerExtColors;
    QHash<QString, QPair<QColor, QColor>> m_extColors; // id -> {light, dark}
};

} // namespace nextpilot::plotscope::workbench
