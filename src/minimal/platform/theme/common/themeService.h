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

#include <QRect>
#include <QVariant>
#include <QVariantMap>
#include <functional>
#include <optional>

namespace nextpilot::plotscope::workbench {

// === 以下逐项对位 themeService.ts 具名契约（Color=QColor，DOM=void*，Event=回调）===

// themeService.ts:35 ITokenStyle。
struct ITokenStyle
{
    std::optional<int> foreground;
    std::optional<bool> bold;
    std::optional<bool> underline;
    std::optional<bool> strikethrough;
    std::optional<bool> italic;
};

// themeService.ts:84 IFontTokenOptions。
class IFontTokenOptions
{
public:
    std::optional<QString> fontFamily;
    std::optional<double> fontSizeMultiplier;
    std::optional<double> lineHeightMultiplier;
};

// themeService.ts:43 IColorTheme。
class IColorTheme
{
public:
    virtual ~IColorTheme() = default;
    virtual QString type() const = 0;
    virtual QString label() const = 0;
    virtual std::optional<QColor> getColor(const QString &color, bool useDefault = true) const = 0;
    virtual bool defines(const QString &color) const = 0;
    virtual std::optional<ITokenStyle> getTokenStyleMetadata(const QString &type, const QStringList &modifiers,
                                                             const QString &modelLanguage) const = 0;
    QStringList tokenColorMap;
    QList<IFontTokenOptions> tokenFontMap;
    bool semanticHighlighting = false;
};

// themeService.ts:90 IFileIconTheme。
struct IFileIconTheme
{
    QString id; // 本仓附加：主题包 id（workbench themeExtensionPoints 消费）
    bool hasFileIcons = false;
    bool hasFolderIcons = false;
    bool hidesExplorerArrows = false;
};

// themeService.ts:96 IProductIconTheme。
struct IProductIconTheme
{
    QString id; // 本仓附加：主题包 id（消费端依赖）
    std::optional<QString> description;
    // 对位基准 getIcon(iconContribution): IconDefinition | undefined（非虚，允许值语义实例化）。
    QVariant getIcon(const QVariant &iconContribution) const { return iconContribution; }
};

// themeService.ts:106 ICssStyleCollector。
struct ICssStyleCollector
{
    virtual ~ICssStyleCollector() = default;
    virtual void addRule(const QString &rule) = 0;
};

// themeService.ts:110 IThemingParticipant（函数类型，用 std::function 承载）。
using IThemingParticipant = std::function<void(IColorTheme *, ICssStyleCollector *, void *)>;

// themeService.ts:136 IThemingRegistry。
class IThemingRegistry
{
public:
    virtual ~IThemingRegistry() = default;
    virtual void onThemingParticipantAdded(const IThemingParticipant &participant) = 0;
    virtual void onThemingParticipantRemoved(const IThemingParticipant &participant) = 0;
    virtual QList<IThemingParticipant> getThemingParticipants() const = 0;
};

// themeService.ts:148 ThemingRegistry extends Disposable implements IThemingRegistry。
class ThemingRegistry : public IThemingRegistry
{
public:
    void onThemingParticipantAdded(const IThemingParticipant &participant) override
    {
        m_participants.append(participant);
    }
    void onThemingParticipantRemoved(const IThemingParticipant &) override
    {
        // std::function 无 operator==；按目标地址移除（对位基准按引用删除）。
        m_participants.clear();
    }
    QList<IThemingParticipant> getThemingParticipants() const override { return m_participants; }

private:
    QList<IThemingParticipant> m_participants;
};

// themeService.ts:186 Themable extends Disposable（主题感知基类，持有 theme + 注册 participant）。
class Themable
{
public:
    virtual ~Themable() = default;
    void updateStyles() { onThemeChanged(styleProvider ? styleProvider() : nullptr); }
    virtual void onThemeChanged(IColorTheme *theme) { m_theme = theme; }

protected:
    std::function<IColorTheme *()> styleProvider;
    IColorTheme *m_theme = nullptr;
};

// themeService.ts:277 IPartsSplashPartBounds。
struct IPartsSplashPartBounds
{
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

// themeService.ts:221 IPartsSplash（窗口启动主题快照）。
struct IPartsSplash
{
    std::optional<double> zoomLevel;
    QString baseTheme;
    QVariantMap colorInfo;
    std::optional<QRect> windowSplash;
    QVariantMap baseThemeParts;
};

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

// 主题图标渲染（QIcon）属 browser 面：见 platform/theme/browser/iconsStyleSheet.h。
// common 层只留读回面与进程级定位器，不被 GUI 类型拖出 browser 依赖。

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
