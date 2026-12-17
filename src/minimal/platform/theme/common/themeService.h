#pragma once

// 主题服务读回面（VSCode `IThemeService` 对位，位于 `vs/platform/theme/common/themeService.ts`）：
// 只收当前主题、token 取色、变更订阅，**不含切换方法**——VSCode platform 层主题接口无
// `setTheme`，切换属于 workbench 层（`IWorkbenchThemeService`）。进程级静态状态不在这里。
//
// 主题 id 沿用 VSCode `IWorkbenchTheme.id` 的口径（`light` / `dark`），不把
// `WorkbenchThemeService::Theme` 实现枚举泄漏到 common 接口。

#include <QColor>
#include <QVariant>
#include <QIcon>
#include "base/common/themables.h"
#include "platform/instantiation/common/instantiation.h"
#include "platform/theme/common/theme.h"
#include <QMetaObject>
#include <QString>

#include <functional>
#include <optional>
#include <tuple>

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

// themeService.ts:43 IColorTheme。基准全库只有这一份声明（colorUtils.ts:13 只是 import 使用），
// 本仓的取色机制（ColorRegistry / executeTransform / resolveColorValue）一律用这一份。
// type() 按基准 :44 `readonly type: ColorScheme` 返回 ColorScheme；getColor/defines 的入参在基准是
// ColorIdentifier（colorUtils.ts:19 的 string 别名，本仓为 QString），此处不写别名以免与
// colorUtils.h 形成 include 环。
class IColorTheme
{
public:
    virtual ~IColorTheme() = default;
    virtual theme::ColorScheme type() const = 0;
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
    // top / left / width / height 为基准顺序（原实现的 x / y 用词不在基准里）。
    int top = 0;
    int left = 0;
    int width = 0;
    int height = 0;
    std::optional<int> cornerRadius;
    // outerEdges?: { left; right; top; bottom }：基准内联对象字面量，按仓内约定用 std::tuple 承载。
    std::optional<std::tuple<bool, bool, bool, bool>> outerEdges;
};

// themeService.ts:221 IPartsSplash（窗口启动主题快照）。
// colorInfo / layoutInfo 是基准的内联对象字面量（无具名类型），按声明顺序用 std::tuple 承载；
// 字段顺序与可选性逐项对位，注释给出下标与字段名。
struct IPartsSplash
{
    std::optional<double> zoomLevel;
    theme::ThemeTypeSelector baseTheme;
    // 0 background(string) / 1 foreground / 2 editorBackground / 3 titleBarBackground /
    // 4 titleBarInactiveBackground / 5 titleBarBorder / 6 activityBarBackground / 7 activityBarBorder /
    // 8 modernActivityBarBackground / 9 modernActivityBarInactiveBackground / 10 modernActivityBarBorder /
    // 11 modernPanelBorder / 12 modernUIShellBackground / 13 modernUIInactiveShellBackground /
    // 14 sideBarBackground / 15 sideBarBorder / 16 panelBackground / 17 editorGroupBorder /
    // 18 editorBorder / 19 surfaceBackground / 20 surfaceBorder / 21 agentsPanelBackground /
    // 22 agentsPanelBorder / 23 statusBarBackground / 24 statusBarInactiveBackground /
    // 25 statusBarBorder / 26 statusBarNoFolderBackground / 27 windowBorder
    std::tuple<QString, std::optional<QString>, std::optional<QString>, std::optional<QString>, std::optional<QString>,
               std::optional<QString>, std::optional<QString>, std::optional<QString>, std::optional<QString>,
               std::optional<QString>, std::optional<QString>, std::optional<QString>, std::optional<QString>,
               std::optional<QString>, std::optional<QString>, std::optional<QString>, std::optional<QString>,
               std::optional<QString>, std::optional<QString>, std::optional<QString>, std::optional<QString>,
               std::optional<QString>, std::optional<QString>, std::optional<QString>, std::optional<QString>,
               std::optional<QString>, std::optional<QString>, std::optional<QString>>
        colorInfo;
    // 0 sideBarSide(string) / 1 editorPartMinWidth / 2 titleBarHeight / 3 activityBarWidth /
    // 4 sideBarWidth / 5 auxiliaryBarWidth / 6 statusBarHeight / 7 windowBorder(bool) /
    // 8 windowBorderRadius(string|undefined) / 9 modernUI(bool) / 10 modernUICompact(bool) /
    // 11 panelSpacing(optional) / 12 partBounds：{ activityBar?; sideBar|undefined; auxiliaryBar|undefined;
    // panel|undefined; editor|undefined }（可选性差异在 C++ 统一落为 optional）
    std::optional<std::tuple<
        double, double, double, double, double, double, bool, std::optional<QString>, bool, bool, std::optional<double>,
        std::optional<std::tuple<std::optional<IPartsSplashPartBounds>, std::optional<IPartsSplashPartBounds>,
                                 std::optional<IPartsSplashPartBounds>, std::optional<IPartsSplashPartBounds>,
                                 std::optional<IPartsSplashPartBounds>>>>>
        layoutInfo;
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
// （src/plotscope/workbench/contrib）不链接外壳主题库，必须有这条只读通道，才能在未装配时优雅降级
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
