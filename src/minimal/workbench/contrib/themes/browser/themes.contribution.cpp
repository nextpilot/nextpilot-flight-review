#include "workbench/contrib/themes/browser/themes.contribution.h"

#include "workbench/services/themes/browser/workbenchThemeService.h" // Extensions::ThemeManager

namespace nextpilot::plotscope::workbench::themes {

namespace {

// 对位基准两条匿名 Action2 的公共声明面：元数据（id/title/category: Preferences）+ f1 贡献
// 到 MenuId.CommandPalette（等价 registerAction2 的 f1: true）+ handler。
void registerThemeCommand(commands::CommandsRegistry &commands, MenuRegistry &menus, const QString &id,
                          const QString &title, commands::ICommandHandler handler)
{
    commands::CommandPresentation metadata;
    metadata.id = id;
    metadata.title = title;
    metadata.category = QStringLiteral("首选项");
    metadata.provider = QStringLiteral("app.shell");
    (void)commands.addCommandPresentation(metadata);
    // 对位 registerAction2 的 f1 分支：内置命令显式贡献到 MenuId.CommandPalette。
    (void)menus.appendMenuItem(MenuId::commandPalette(),
                               RibbonMenuItem(id, QString(), QString(), QVariant(), 0, QStringLiteral("app.skeleton")));
    (void)commands.registerCommand(id, std::move(handler));
}

} // namespace

void registerThemesContribution(commands::CommandsRegistry &commands, MenuRegistry &menus,
                                commands::KeybindingsRegistry &keybindings)
{
    Q_UNUSED(keybindings); // 基准 selectTheme 的 Ctrl+K Ctrl+T 和弦键位本仓键位表未承载和弦

    // 对位 themes.contribution.ts:407-419：选主题。基准弹主题 QuickPick；本仓主题集合只有
    // light/dark（无 marketplace / 扩展主题），run 直接按 args["theme"] 选主题（承载差异见 PR）。
    commands::ICommandHandler selectTheme = [](const instantiation::ServicesAccessor &accessor,
                                               const QVariantMap &args) -> QVariant {
        auto *themeService = accessor.get(Extensions::ThemeManager);
        if (!themeService)
            return QVariant();
        const QString name = args.value(QStringLiteral("theme"), QStringLiteral("light")).toString();
        themeService->setTheme(name == QStringLiteral("dark") ? QStringLiteral("dark") : QStringLiteral("light"));
        return QVariant(themeService->currentTheme());
    };
    registerThemeCommand(commands, menus, QString::fromLatin1(SelectColorThemeCommandId), QStringLiteral("颜色主题"),
                         std::move(selectTheme));

    // 对位 themes.contribution.ts:788-796：明暗互换。基准在 detectColorScheme 开启时拒绝切换
    // 并提示；本仓无 detectColorScheme 配置（随系统主题跟随未承载），故直接互换。
    commands::ICommandHandler toggleLightDarkThemes = [](const instantiation::ServicesAccessor &accessor,
                                                         const QVariantMap &) -> QVariant {
        auto *themeService = accessor.get(Extensions::ThemeManager);
        if (!themeService)
            return QVariant();
        const bool dark = themeService->currentTheme() == QStringLiteral("dark");
        themeService->setTheme(dark ? QStringLiteral("light") : QStringLiteral("dark"));
        return QVariant(themeService->currentTheme());
    };
    registerThemeCommand(commands, menus, QString::fromLatin1(toggleLightDarkThemesCommandId),
                         QStringLiteral("在浅色/深色主题之间切换"), std::move(toggleLightDarkThemes));
}

} // namespace nextpilot::plotscope::workbench::themes
