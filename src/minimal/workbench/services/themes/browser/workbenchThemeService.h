#pragma once

#include "platform/configuration/common/configuration.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/theme/common/theme.h"
#include "platform/theme/common/colorUtils.h"
#include "workbench/services/themes/common/workbenchThemeService.h"
#include "workbench/services/themes/common/themeExtensionPoints.h"
#include "base/common/errors.h"
#include "base/common/themables.h"
#include "platform/extensions/common/extensions.h"
#include "workbench/common/contributions.h"

#include <optional>

#include <QColor>
#include <QIcon>
#include <QMap>
#include <QObject>
#include <QPalette>
#include <QString>

namespace nextpilot::plotscope::workbench {

class ILanguageService;  // 文件图标 languageIds 兜底层（getIconClasses 对位）
class DatatypesRegistry; // 文件图标 datatype 兜底层（contributes.datatypes，仓内扩展点）

// 主题管理：语义 token -> 双主题色值 -> QSS，一条链收口。
//
// 边界：
//   · **纯 token 层在 platform/theme/common**（ColorRegistry）：基准色表注册机制、默认色解析、
//     系列分类色与可读性适配——无状态、无 Widgets，只依赖 QtGui 值类型。
//   · **本类留在 workbench**：当前主题状态与 Settings 持久化、扩展包兜底色、
//     QSS/palette 生成、themeChanged 信号与 theme.* 意图认领；静态取色入口
//     仅作委托转发，供既有调用方按原口径取色。
//
// 设计：
//   · **token 化**：颜色以语义 token 表达（text / textDim / accent ...），
//     十六进制色值只在 platform/theme/common/colors 的 registerColor 调用里出现一次；
//     视图代码一律 WorkbenchThemeService::color(token) / styleSheet()，符合根 AGENTS.md。
//   · **不认识第三方**：WorkbenchThemeService 只产出 token/色/QSS 并发 themeChanged；
//     SARibbon / ADS 的换肤由绑定器订阅 themeChanged 自己套用（//     只有绑定器知道 SARibbon/ADS）。于是 core/host 与 GUI 第三方都不污染。
//   · **走命令**：workbench.action.selectTheme / workbench.action.toggleLightDarkThemes
//     由 Workbench 注册命令，与 CLI/脚本同一条命令路径；本类只提供纯操作。
class WorkbenchThemeService final : public QObject, public IWorkbenchThemeService, public IColorTheme
{
    Q_OBJECT
public:
    // 主题枚举统一到 platform/theme/common/theme.h 的 ColorScheme（对位基准 theme.ts:9）。
    using Theme = nextpilot::plotscope::theme::ColorScheme;

    explicit WorkbenchThemeService(nextpilot::plotscope::configuration::ConfigurationService &settings,
                                   QObject *parent = nullptr);
    ~WorkbenchThemeService() override;

    // --- IWorkbenchThemeService（继承 IThemeService 读回面）---
    QString currentTheme() const override;
    void setTheme(const QString &id) override;
    QColor color(const QString &token) const override;
    QMetaObject::Connection onDidChangeTheme(std::function<void(const QString &themeId)> listener) override;

    // --- IColorTheme（themeService.ts:43，唯一声明在 platform/theme/common/themeService.h）---
    // 本类即当前 IColorTheme：type/label/getColor/defines/token 面。getColor 照抄基准——
    // 主题覆盖（扩展 contributes.colors）优先，未命中回退 ColorRegistry.resolveDefaultColor。
    nextpilot::plotscope::theme::ColorScheme type() const override;
    QString label() const override;
    std::optional<QColor> getColor(const nextpilot::plotscope::theme::ColorIdentifier &id,
                                   bool useDefault = true) const override;
    bool defines(const nextpilot::plotscope::theme::ColorIdentifier &id) const override;
    // 基准 IColorTheme.getTokenStyleMetadata（themeService.ts:64）读 token 着色规则；本仓没有
    // 语义高亮来源，返回空并如实标注未实现。
    std::optional<ITokenStyle> getTokenStyleMetadata(const QString &type, const QStringList &modifiers,
                                                     const QString &modelLanguage) const override;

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
    void registerExtensionColors(const QString &owner, const QList<nextpilot::plotscope::workbench::IColor> &colors);
    void unregisterExtensionColors(const QString &owner);
    void setTheme(Theme theme);
    void toggle();

    // --- 主题深度项：colorCustomizations（对位 IWorkbenchThemeService 设置应用）---
    // 用户自定义 token 覆盖色（workbench.colorCustomizations）；优先级高于扩展色与注册表默认。
    // 设置后重算并应用（对位基准主题变更触发 onDidChangeTheme）。
    void setColorCustomizations(const IColorCustomizations &customizations);
    const IColorCustomizations &colorCustomizations() const { return m_colorCustomizations; }

    // 把当前主题完整应用一遍（全局 QSS + 发 themeChanged 让 ribbon 跟上）。
    // 启动时调用：把 settings 里读到的初始值真正落到界面上。
    void applyCurrent();

    // --- token 取色（UI 颜色的唯一来源）---
    // 当前主题（含扩展包兜底色）见上方 IWorkbenchThemeService::color。
    // 静态入口委托 theme::ColorRegistry + IColorTheme（对位基准取色机制，可测试）。
    static QColor color(Theme theme, const QString &token); // 指定主题
    static QColor seriesColor(int index, Theme theme);      // 数据语义色（charts.* 系列）
    static QColor adaptColor(const QColor &c, Theme theme); // 按主题微调色，保证可读

    // --- 进程级当前主题（供 delegate 绘制时取色）---
    //
    // 过渡兼容：业务绘制委托仍按静态入口取色。静态入口只转发到当前实例，
    // 主题与扩展 token 状态本身只存在实例里（不再有进程级静态表）。
    static Theme activeTheme();
    static QColor themeColor(const QString &token);
    // 解析后的语义色：内置表优先，未命中查模块/包声明的扩展 token 兜底色。
    // 供上层绘制代码（如 AxesView）把 token 实色推给下层绘图库。
    static QColor resolvedColor(const QString &token);
    // 图标取用入口：对位基准 `IWorkbenchThemeService.getProductIconTheme()` 的消费面。
    // `ThemeIcon.color` 有值时按该 token 着色，否则用 `foreground`。
    static QIcon iconFor(const nextpilot::plotscope::base::ThemeIcon &icon);

    // 文件类型图标（对位基准 `getIconClasses(modelService, languageService, resource)`，
    // 数据为官方 Seti 三张关联表逐键照抄）：
    //   1) fileNames：完整 basename 精确命中；
    //   2) fileExtensions：全后缀组合（`a.eslintrc.js` 先试 `eslintrc.js`…官方键序内后命中者优先）；
    //   3) languageIds：detectLanguageId——`modelLanguageId`（打开 model 的特定语言）优先，
    //      否则 `guessLanguageIdByFilepathOrFirstLine`；命中后先查主题 languageIds 覆盖层
    //      （coveredLanguages 内，`.sh`/`.sql`/`.py` 等全靠此层），未覆盖才读
    //      contributes.languages[].icon（ILanguageContribution.iconLight/iconDark）兜底。
    //   4) datatypes：仓内扩展点 contributes.datatypes 的 icon 兜底（基准无对位物）。
    //      `.csv`/`.ulg`/`.mdf4` 这类数据格式**不是语言**，不进 ILanguageService
    //      `.csv` 官方 Seti fe 表已覆盖走 2)，
    //      其余格式仅当声明携带 icon 时在此层覆盖 default。
    // SVG 自带 light/dark 官方配色，按当前主题选资源（不经单色重着色，对位 fileIconTheme
    // 图标 fontColor 不被 workbench.colorCustomizations 覆盖）。官方命中但本仓资源子集
    // 缺失的键落「default」，不改写官方映射。
    // path 可为完整路径或纯文件名；languages/datatypes 为空时跳过对应层（headless/单测），
    // 与基准无 languageService 时行为一致。
    static QIcon fileIconFor(const QString &pathOrName,
                             const nextpilot::plotscope::workbench::ILanguageService *languages = nullptr,
                             const QString &modelLanguageId = {},
                             const nextpilot::plotscope::workbench::DatatypesRegistry *datatypes = nullptr);
    // 仅供测试/对位：返回 path 命中的 seti 图标名（如 cpp/python/json/default）。
    static QString fileIconIdFor(const QString &pathOrName,
                                 const nextpilot::plotscope::workbench::ILanguageService *languages = nullptr,
                                 const QString &modelLanguageId = {},
                                 const nextpilot::plotscope::workbench::DatatypesRegistry *datatypes = nullptr);

    // --- QSS 生成 ---
    // 全局样式（QApplication::setStyleSheet）。QSS 模板中的颜色全部来自 token。
    QString styleSheet() const;
    // 与 QSS 配套的调色板：SARibbon 内部、画布等吃 palette 的控件靠它换肤。
    // 所有颜色同样来自 token，不含硬编码。
    QPalette palette() const;
    // 运行时内联样式：把 QSS 片段里的 $(token) 占位符替换成当前主题的实色。
    // ：内联样式必须当场 map，不能依赖启动扫描（后加的控件才不会残留旧主题色）。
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
    Theme m_current = Theme::LIGHT;
    QHash<QString, QColor> m_extTokens;
    QList<nextpilot::plotscope::workbench::ThemeTokenSpec> m_baseExtTokens;
    QMap<QString, QList<nextpilot::plotscope::workbench::ThemeTokenSpec>> m_ownerExtTokens;
    QMap<QString, QList<nextpilot::plotscope::workbench::IColor>> m_ownerExtColors;
    QHash<QString, QPair<QColor, QColor>> m_extColors; // id -> {light, dark}
    IColorCustomizations m_colorCustomizations;        // workbench.colorCustomizations（用户覆盖）
};

} // namespace nextpilot::plotscope::workbench

// 服务标识（对位 VSCode 各服务文件内 Extensions 常量；去 k 前缀）。
namespace nextpilot::plotscope::workbench {
namespace Extensions {
constexpr ::nextpilot::plotscope::instantiation::ServiceIdentifier<
    ::nextpilot::plotscope::workbench::WorkbenchThemeService>
    ThemeManager{"themes.manager"};
} // namespace Extensions
} // namespace nextpilot::plotscope::workbench
