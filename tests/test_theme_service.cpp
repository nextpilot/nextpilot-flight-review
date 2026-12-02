// A0-M6d 回归：WorkbenchThemeService 实现 IThemeService，主题状态与取色走实例；
// 全局 QSS 不再生成 SARibbon/ADS 选择器。

#include "WorkbenchThemeService.h"
#include "platform/theme/common/IThemeService.h"
#include "platform/configuration/common/ConfigurationService.h"

#include <QApplication>
#include <QColor>
#include <QString>

#include <cstdio>

namespace {

int g_failures = 0;

void check(bool condition, const char *what)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++g_failures;
    }
}

} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);

    nextpilot::plotscope::configuration::ConfigurationService settings;
    nextpilot::plotscope::workbench::WorkbenchThemeService theme(settings);

    // 默认 light，id 是 string；接口取到的就是实例本身。
    check(theme.currentTheme() == QStringLiteral("light"), "default theme id is light");
    nextpilot::plotscope::workbench::IThemeService *service = &theme;
    check(service->currentTheme() == QStringLiteral("light"), "IThemeService currentTheme");

    int changes = 0;
    QString lastId;
    auto connection = theme.onDidChangeTheme([&](const QString &id) {
        ++changes;
        lastId = id;
    });
    theme.setTheme(QStringLiteral("dark"));
    check(theme.currentTheme() == QStringLiteral("dark"), "setTheme dark");
    check(changes == 1 && lastId == QStringLiteral("dark"), "onDidChangeTheme id");

    for (const char *token : {"window", "panel", "border", "accent", "accentText", "text", "textDim", "textMuted"})
    {
        const QColor color = service->color(QString::fromLatin1(token));
        check(color.isValid() && color != QColor(QStringLiteral("#FF00FF")), "builtin token color valid");
    }

    // 主题服务不再产出第三方选择器：Ribbon/ADS 选择器归绑定器。
    const QString qss = theme.styleSheet();
    check(!qss.contains(QStringLiteral("SARibbonBar")), "theme qss has no SARibbonBar selector");
    check(!qss.contains(QStringLiteral("ads--")), "theme qss has no ADS selector");

    QObject::disconnect(connection);
    theme.setTheme(QStringLiteral("light"));
    check(theme.currentTheme() == QStringLiteral("light"), "setTheme light");
    return g_failures == 0 ? 0 : 1;
}
