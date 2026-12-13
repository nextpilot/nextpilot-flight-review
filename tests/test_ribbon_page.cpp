// Ribbon 当前页保持：重建与命令执行不得把用户所在页打回第 0 页。

#include "workbench.h"
#include "product.h"
#include "parts/titlebar/titlebarPart.h"
#include "parts/activitybar/activitybarPart.h"
#include "platform/actions/common/actions.h"

#include <QApplication>

#include "doctest_compat.h"

namespace {

constexpr const char *kExtRoot = "/tmp/ps-ribbon-page-ext";
constexpr const char *kWsRoot = "/tmp/ps-ribbon-page-ws";
constexpr const char *kViewPage = "ribbon.page.view";

nextpilot::plotscope::product::IProductConfiguration makeSpec()
{
    nextpilot::plotscope::product::IProductConfiguration spec;
    spec.id = QStringLiteral("ribbon-page-test");
    spec.displayName = QStringLiteral("Ribbon Page Test");
    spec.workspaceFolder = QString::fromLatin1(kWsRoot);
    return spec;
}

} // namespace

TEST_CASE("ribbon.rebuildKeepsPage")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char arg0[] = "ribbon-page-test";
    static char *argv[] = {arg0};
    int argc = 1;
    QApplication app(argc, argv);

    nextpilot::plotscope::workbench::Workbench window(makeSpec(), QString(), QString::fromLatin1(kExtRoot));
    window.startup();
    auto *ribbon = window.titlebarPart();
    REQUIRE(ribbon != nullptr);

    REQUIRE(ribbon->setRibbonPage(QString::fromLatin1(kViewPage)));
    CHECK(ribbon->currentRibbonPageArea() == QString::fromLatin1(kViewPage));

    ribbon->refresh();

    CHECK(ribbon->currentRibbonPageArea() == QString::fromLatin1(kViewPage));
}

TEST_CASE("ribbon.rebuildMissingPageFallsBackToZero")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char arg0[] = "ribbon-page-fallback";
    static char *argv[] = {arg0};
    int argc = 1;
    QApplication app(argc, argv);

    nextpilot::plotscope::workbench::Workbench window(makeSpec(), QString(), QString::fromLatin1(kExtRoot));
    window.startup();
    auto *ribbon = window.titlebarPart();
    REQUIRE(ribbon != nullptr);

    REQUIRE(ribbon->setRibbonPage(QString::fromLatin1(kViewPage)));

    // 换成只有 home/file 两页的菜单集，模拟原页在下次重建时消失。
    nextpilot::plotscope::workbench::MenuRegistry menus;
    menus.registerMenu(QStringLiteral("ribbon.page.home"), QStringLiteral("Home"), 0, QStringLiteral("t"));
    menus.registerMenu(QStringLiteral("ribbon.page.file"), QStringLiteral("File"), 1, QStringLiteral("t"));
    ribbon->setMenuRegistry(&menus);

    ribbon->refresh();

    CHECK(ribbon->currentPage() == 0);
    CHECK(ribbon->currentRibbonPageArea() == QStringLiteral("ribbon.page.home"));
}

TEST_CASE("ribbon.programmaticActivateKeepsPage")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char arg0[] = "ribbon-page-activate";
    static char *argv[] = {arg0};
    int argc = 1;
    QApplication app(argc, argv);

    nextpilot::plotscope::workbench::Workbench window(makeSpec(), QString(), QString::fromLatin1(kExtRoot));
    window.startup();
    auto *ribbon = window.titlebarPart();
    auto *activitybar = window.activitybarPart();
    REQUIRE(ribbon != nullptr);
    REQUIRE(activitybar != nullptr);

    REQUIRE(ribbon->setRibbonPage(QString::fromLatin1(kViewPage)));
    const QString before = ribbon->currentRibbonPageArea();

    // 程序性激活（No）走完整 activate 流程但不切 ribbon 页。
    // minimal 模式无 Activity 入口时该用例退化为当前页守卫。
    const QStringList ids = activitybar->activityIds();
    if (!ids.isEmpty())
        activitybar->activate(ids.first(), nextpilot::plotscope::workbench::ActivitybarPart::RibbonSync::No);
    CHECK(ribbon->currentRibbonPageArea() == before);
}

TEST_CASE("ribbon.commandKeepsPage")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char arg0[] = "ribbon-page-command";
    static char *argv[] = {arg0};
    int argc = 1;
    QApplication app(argc, argv);

    nextpilot::plotscope::workbench::Workbench window(makeSpec(), QString(), QString::fromLatin1(kExtRoot));
    window.startup();
    auto *ribbon = window.titlebarPart();
    REQUIRE(ribbon != nullptr);

    REQUIRE(ribbon->setRibbonPage(QString::fromLatin1(kViewPage)));

    QString error;
    const bool ok = window.invokeCommand(QStringLiteral("theme.toggle"), &error);
    REQUIRE(ok);

    CHECK(ribbon->currentRibbonPageArea() == QString::fromLatin1(kViewPage));
}
