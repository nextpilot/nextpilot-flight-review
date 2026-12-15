// Ribbon 当前页保持：重建与命令执行不得把用户所在页打回第 0 页。

#include "workbench.h"
#include "product.h"
#include "parts/titlebar/titlebarPart.h"
#include "parts/activitybar/activitybarPart.h"
#include "platform/actions/common/actions.h"
#include "workbench/services/views/common/viewsService.h"

#include <QApplication>

#include "doctest_compat.h"

namespace {

constexpr const char *kExtRoot = "/tmp/ps-ribbon-page-ext";
constexpr const char *kWsRoot = "/tmp/ps-ribbon-page-ws";
constexpr const char *kViewPage = "ribbon.page.view";
constexpr const char *kStubActivity = "ribbon.test.activity";

using namespace nextpilot::plotscope::workbench;

// 最小视图服务桩：只提供一条 activitybar 容器声明，其 ribbonPage 指向 view 页。
// 其余读回一律空，open/close 不落地——本测试只验证 activate 的 ribbon 联动开关。
class StubViewsService final : public IViewsService
{
public:
    explicit StubViewsService(const QString &activityId, const QString &ribbonPage)
        : m_container{makeContainer(activityId, ribbonPage)}
    {
    }

    QList<IViewContainer> containersIn(const QString &area) const override
    {
        return area == QStringLiteral("activitybar") ? QList<IViewContainer>{m_container} : QList<IViewContainer>{};
    }
    QList<IView> viewsInContainer(const QString &) const override { return {}; }
    IViewContainer containerForId(const QString &id) const override
    {
        return id == m_container.id ? m_container : IViewContainer{};
    }
    IView viewForId(const QString &) const override { return {}; }
    std::unique_ptr<nextpilot::plotscope::base::IDisposable> registerViewProvider(const QString &, ViewFactory,
                                                                                  const QString &) override
    {
        return nullptr;
    }
    QWidget *openView(const QString &, bool) override { return nullptr; }
    void closeView(const QString &) override {}
    bool isViewVisible(const QString &) const override { return false; }
    QWidget *getActiveViewWithId(const QString &) const override { return nullptr; }
    int closeViewsOfOwner(const QString &) override { return 0; }

private:
    static IViewContainer makeContainer(const QString &id, const QString &ribbonPage)
    {
        IViewContainer c;
        c.id = id;
        c.title = id;
        c.area = QStringLiteral("activitybar");
        c.ribbonPage = ribbonPage;
        return c;
    }
    IViewContainer m_container;
};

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

    // 桩先于 window 声明，析构晚于 window——注入的借用指针全程有效。
    StubViewsService stub(QString::fromLatin1(kStubActivity), QString::fromLatin1(kViewPage));
    nextpilot::plotscope::workbench::Workbench window(makeSpec(), QString(), QString::fromLatin1(kExtRoot));
    window.startup();
    auto *ribbon = window.titlebarPart();
    auto *activitybar = window.activitybarPart();
    REQUIRE(ribbon != nullptr);
    REQUIRE(activitybar != nullptr);

    // 注入一条带 ribbonPage 的 activitybar 声明。activate 的切页走 views 读回 + ribbon，
    // 不依赖 activitybar 控件是否挂载，两种构建模式下都能真跑。
    activitybar->setViewsService(&stub);

    // 先落在第 0 页，确保下面两次激活的起点不是目标页。
    REQUIRE(ribbon->setRibbonPage(QStringLiteral("ribbon.page.home")));
    const QString home = ribbon->currentRibbonPageArea();

    // 程序性激活（No）：走完整 activate，但不切 ribbon 页。
    REQUIRE(activitybar->activate(QString::fromLatin1(kStubActivity), ActivitybarPart::RibbonSync::No));
    CHECK(ribbon->currentRibbonPageArea() == home);

    // 用户激活（Yes）：必须联动到该 activity 声明的 ribbon 页。
    REQUIRE(activitybar->activate(QString::fromLatin1(kStubActivity), ActivitybarPart::RibbonSync::Yes));
    CHECK(ribbon->currentRibbonPageArea() == QString::fromLatin1(kViewPage));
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
    const bool ok = window.invokeCommand(QStringLiteral("workbench.action.toggleLightDarkThemes"), &error);
    REQUIRE(ok);

    CHECK(ribbon->currentRibbonPageArea() == QString::fromLatin1(kViewPage));
}
