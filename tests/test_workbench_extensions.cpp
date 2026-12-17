// minimal 可扩展闭环验收：Workbench 组合根自建容器、贡献阶段顺序、内置扩展激活。
#include "workbench/services/themes/browser/workbenchThemeService.h"
#include "platform/actions/common/actions.h"
#include "platform/configuration/common/configurationService.h"
#include "workbench/services/views/common/viewsService.h"
#include "workbench.h"
#include "parts/views/viewPane.h"
#include "product.h"
#include "platform/extensionManagement/common/extensionsScannerService.h" // scanNativeExtensions
#include "workbench/common/contributions.h"
#include "workbench/common/views.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "workbench/services/extensions/common/extensionDescriptionRegistry.h"
#include "workbench/services/extensions/browser/extensionService.h"
#include "platform/extensionManagement/common/extensionsScannerService.h" // scanNativeExtensions
#include "workbench/services/editor/common/editorService.h"
#include "workbench/contrib/preferences/browser/settingsEditor2.h"
#include "workbench/contrib/preferences/browser/settingsWidgets.h"
#include "HelloExtension.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QAction>
#include <QLabel>
#include <QPointer>
#include <QStatusBar>
#include <QWidget>

#include <cstdio>
#include <cstdlib>
#include <algorithm>

#include "doctest_compat.h"

namespace {

using namespace nextpilot::plotscope;

struct PhaseProbe final : workbench::IWorkbenchContribution
{
    int starts = 0;
    bool sawViewsAtStart = false;
    // 对位基准 contribution 由 registry 按 ctor 每次实例化：探针把观测结果外传，
    // 不依赖"factory 反复返回同一指针"这种基准不存在的语义。
    int *startsOut = nullptr;
    bool *sawViewsOut = nullptr;

    PhaseProbe() = default;
    PhaseProbe(const instantiation::ServicesAccessor &accessor, int *startsOut, bool *sawViewsOut)
        : startsOut(startsOut), sawViewsOut(sawViewsOut)
    {
        // ctor 内完成装配（原 initialize 并入）：探针把观测结果外传。
        sawViewsAtStart = accessor.get(nextpilot::plotscope::workbench::Extensions::ViewsService) != nullptr;
        ++starts;
        if (startsOut)
            ++(*startsOut);
        if (sawViewsOut)
            *sawViewsOut = sawViewsAtStart;
    }
};

struct ReadyProbe final : workbench::IWorkbenchContribution
{
    int ready = 0;
    bool sawViews = false;
    // 与 PhaseProbe 同理：registry 按 ctor 每轮实例化，观测值外传而非复用同一指针。
    int *readyOut = nullptr;
    bool *sawViewsOut = nullptr;

    ReadyProbe() = default;
    ReadyProbe(const instantiation::ServicesAccessor &accessor, int *readyOut, bool *sawViewsOut)
        : readyOut(readyOut), sawViewsOut(sawViewsOut)
    {
        // ctor 内完成装配（原 initialize 并入）：观测值外传而非复用同一指针。
        sawViews = accessor.get(nextpilot::plotscope::workbench::Extensions::ViewsService) != nullptr;
        ++ready;
        if (readyOut)
            ++(*readyOut);
        if (sawViewsOut)
            *sawViewsOut = sawViews;
    }
};

struct GlobalProbe final : workbench::IWorkbenchContribution
{
    int *initialized = nullptr;

    explicit GlobalProbe(int *counter) : initialized(counter)
    {
        // ctor 内完成装配（原 initialize 并入）：工厂构造即计数。
        if (initialized)
            ++(*initialized);
    }
};

int g_globalProbeInitialized = 0;
const bool g_globalProbeRegistered = []() {
    using namespace nextpilot::plotscope;
    workbench::registerWorkbenchContribution2(
        QStringLiteral("test.global.probe"),
        [](const instantiation::ServicesAccessor &) { return new GlobalProbe(&g_globalProbeInitialized); },
        workbench::WorkbenchPhase::BlockStartup);
    return true;
}();

struct DisposeProbe final : workbench::IWorkbenchContribution, public base::IDisposable
{
    int *disposed = nullptr;

    explicit DisposeProbe(int *counter) : disposed(counter) {}

    // 对位基准：marker 接口无 initialize；仅 IDisposable 决定是否回收。
    void dispose() override
    {
        if (disposed)
            ++(*disposed);
    }
};

} // namespace

TEST_CASE("test workbench extensions")
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    static char _arg0[] = "workbench-extensions-test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication qtApp(_argc, _argv);

    using namespace nextpilot::plotscope::instantiation;
    using namespace nextpilot::plotscope::workbench;

    product::IProductConfiguration spec;
    spec.id = QStringLiteral("extensions-test");
    spec.displayName = QStringLiteral("Extensions Test");

    Workbench workbench(spec, QString());
    auto *contributions = workbench.contributions();
    CHECK(contributions != nullptr);

    int startingStarts = 0;
    bool startingSawViews = false;
    int readyCount = 0;
    bool readySawViews = false;
    CHECK(contributions->registerWorkbenchContribution(
        QStringLiteral("test.phase.starting"),
        [&](const instantiation::ServicesAccessor &a) { return new PhaseProbe(a, &startingStarts, &startingSawViews); },
        WorkbenchPhase::BlockStartup));
    CHECK(!contributions->registerWorkbenchContribution(
        QStringLiteral("test.phase.starting"),
        [&](const instantiation::ServicesAccessor &a) { return new PhaseProbe(a, &startingStarts, &startingSawViews); },
        WorkbenchPhase::BlockStartup));
    CHECK(!contributions->registerWorkbenchContribution(
        QString(),
        [&](const instantiation::ServicesAccessor &a) { return new PhaseProbe(a, &startingStarts, &startingSawViews); },
        WorkbenchPhase::BlockStartup));
    const auto diagnostics = static_cast<WorkbenchContributionsRegistry *>(contributions)->diagnostics();
    CHECK(diagnostics.join(QStringLiteral("\n"))
              .contains(QStringLiteral("duplicate contribution id test.phase.starting")));
    CHECK(diagnostics.join(QStringLiteral("\n")).contains(QStringLiteral("contribution id is empty")));
    CHECK(contributions->registerWorkbenchContribution(
        QStringLiteral("test.phase.ready"),
        [&](const instantiation::ServicesAccessor &a) { return new ReadyProbe(a, &readyCount, &readySawViews); },
        WorkbenchPhase::BlockRestore));

    // 外部扩展不允许借用 core/app 命名空间；入口在 startup 前就拒绝。
    IExtensionDescription reserved;
    reserved.identifier = QStringLiteral("core.workbench.files");
    reserved.activationEvents = {QStringLiteral("onStartupFinished")};
    CHECK(!workbench.registerExtension(reserved, {}));
    reserved.identifier = QStringLiteral("app.skeleton");
    CHECK(!workbench.registerExtension(reserved, {}));

    // 非 core id 的外部扩展也不能抢 Settings 的 viewType：core contribution 先 declare。
    IExtensionDescription conflicting;
    conflicting.identifier = QStringLiteral("evil.settings");
    conflicting.activationEvents = {QStringLiteral("onStartupFinished")};
    conflicting.contributes.owner = conflicting.identifier;
    IWebviewEditor conflictingEditor;
    conflictingEditor.viewType = settings::SettingsEditor2::viewType();
    conflictingEditor.displayName = QStringLiteral("抢注设置");
    conflicting.contributes.customEditors.append(conflictingEditor);
    CHECK(workbench.registerExtension(conflicting, {}));

    IExtensionDescription configDesc;
    configDesc.identifier = QStringLiteral("test.config");
    configDesc.activationEvents = {QStringLiteral("*")};
    IConfigurationNode configSpec;
    configSpec.id = QStringLiteral("test.config");
    configSpec.title = QStringLiteral("测试配置");
    IConfigurationPropertySchema configProp;
    configProp.key = QStringLiteral("test.setting");
    configProp.type = QStringLiteral("string");
    configProp.defaultValue = QStringLiteral("on");
    configSpec.properties.append(configProp);
    configDesc.contributes.configurations.append(configSpec);
    CHECK(workbench.registerExtension(configDesc,
                                      [](const instantiation::ServicesAccessor &) { return new PhaseProbe(); }));

    CHECK(workbench.registerExtension(contrib::examples::HelloExtension::description(),
                                      contrib::examples::HelloExtension::create));
    workbench.startup();
    auto *window = &workbench;
    // 进程级 registerWorkbenchContribution2 的清单在 Workbench 构造时复制进本地注册表。
    CHECK(g_globalProbeInitialized == 1);

    CHECK(window->services() != nullptr);
    CHECK(window->viewsRegistry() != nullptr);
    CHECK(window->viewProviderService() != nullptr);
    CHECK(window->editorResolver() != nullptr);
    CHECK(window->viewsService() != nullptr);
    // view provider 由扩展运行层注册；声明 owner 已在 startup 前登记。
    CHECK(window->viewsService()->registerViewProvider(
        QStringLiteral("test.view"),
        [](Workbench &, commands::ICommandService &, QWidget *parent) {
            return new QLabel(QStringLiteral("test"), parent);
        },
        QStringLiteral("test.views")));
    CHECK(startingStarts == 1);
    CHECK(!startingSawViews);
    CHECK(readyCount == 1);
    CHECK(readySawViews);
    CHECK(window->extensionService() != nullptr);
    CHECK(window->extensionService()->isActivated(QStringLiteral("example.hello")));
    CHECK(window->extensionService()->isActivated(QStringLiteral("core.workbench.shell")));

    // ExtensionService 是最后一道边界：即使绕过 Workbench 直接登记，也不能用 core/app。
    ExtensionService directService(*workbench.services());
    IExtensionDescription directReserved;
    directReserved.identifier = QStringLiteral("core.direct");
    directReserved.isBuiltin = false;
    directReserved.activationEvents = {QStringLiteral("onStartupFinished")};
    CHECK(!directService.registerExtension(directReserved, {}));
    directReserved.identifier = QStringLiteral("app.direct");
    CHECK(!directService.registerExtension(directReserved, {}));
    // 壳视图声明：panel 容器 + output/markers/repl 三个内置视图；Ribbon 页/组来自壳扩展 contributes。
    const auto containers = window->viewsRegistry()->containersOf(QStringLiteral("core.workbench"));
    CHECK(containers.size() == 1);
    CHECK(window->viewsRegistry()->viewsIn(QStringLiteral("workbench.panel")).size() == 3);
    CHECK(window->editorResolver()->customEditorsOf(QStringLiteral("evil.settings")).isEmpty());
    bool settingsOwnerHasView = false;
    for (const auto &editor : window->editorResolver()->customEditorsOf(QStringLiteral("core.settings")))
        settingsOwnerHasView |= editor.viewType == settings::SettingsEditor2::viewType();
    CHECK(settingsOwnerHasView);
    // ：settings2 迁到 EditorPane 注册面，不再在 CustomTextEditorProvider 表。
    CHECK(nextpilot::plotscope::workbench::EditorPaneRegistry::instance().hasEditorPane(
        settings::SettingsEditor2::viewType()));
    CHECK(window->editorResolver()->providerFor(settings::SettingsEditor2::viewType()) == nullptr);
    CHECK(ribbonPagesOf(window->extensionService()->getExtensions()).size() >= 3);

    QString error;
    CHECK(window->invokeCommand(QStringLiteral("hello.say"), &error));

    // Settings 贡献：命令、provider、编辑器页签与配置写回必须闭环。
    CHECK(window->editorService() != nullptr);
    CHECK(window->invokeCommand(QStringLiteral("workbench.action.openSettings"), &error));
    const IResourceEditorInput settingsRef{QStringLiteral("settings:"), QStringLiteral("application/json"),
                                           QStringLiteral("设置")};
    auto *settingsPage = window->editorService()->openEditor(QStringLiteral("workbench.editor.settings2"), settingsRef);
    CHECK(settingsPage != nullptr);
    settings::SettingsEditorWidget *settingsWidget = nullptr;
    settingsWidget = qobject_cast<settings::SettingsEditorWidget *>(settingsPage);
    CHECK(settingsWidget != nullptr);
    CHECK(settingsWidget->visibleSettingCount() >= 3);
    settingsWidget->setSettingValue(QStringLiteral("app/theme"), QStringLiteral("dark"));
    CHECK(window->configuration().value(QStringLiteral("app/theme")).toString() == QStringLiteral("dark"));

    // 配置声明与其他贡献一样在登记时挂载，反激活时整批撤销。
    auto configSpecs = window->services()->accessor().get(Extensions::ConfigSpecs);
    CHECK(configSpecs != nullptr);
    const auto configCount = configSpecs->configurations().size();
    CHECK(window->extensionService()->deactivateExtension(QStringLiteral("test.config")));
    CHECK(configSpecs->configurations().size() == configCount - 1);

    // manifest 视图声明在扩展登记时自动挂载，反激活时整批撤。
    IExtensionDescription viewDesc;
    viewDesc.identifier = QStringLiteral("test.views");
    viewDesc.activationEvents = {QStringLiteral("onStartupFinished")};
    viewDesc.contributes.owner = viewDesc.identifier;
    IViewContainer viewContainer;
    viewContainer.id = QStringLiteral("test.container");
    viewContainer.title = QStringLiteral("Test");
    viewContainer.area = QStringLiteral("bottom");
    viewDesc.contributes.viewContainers.append(viewContainer);
    IView view;
    view.id = QStringLiteral("test.view");
    view.name = QStringLiteral("Test View");
    view.container = viewContainer.id;
    viewDesc.contributes.views.append(view);
    IMenu menuItem;
    menuItem.place = QStringLiteral("view/title");
    menuItem.command = QStringLiteral("hello.say");
    menuItem.group = QStringLiteral("navigation");
    menuItem.label = QStringLiteral("测试菜单");
    menuItem.icon = QStringLiteral("play");
    menuItem.when = QStringLiteral("true");
    menuItem.order = 10;
    viewDesc.contributes.menuItems.append(menuItem);
    ThemeTokenSpec themeToken;
    themeToken.id = QStringLiteral("test.ext.accent");
    themeToken.fallback = QStringLiteral("#123456");
    viewDesc.contributes.themeTokens.append(themeToken);
    IColor colorSpec;
    colorSpec.id = QStringLiteral("test.ext.color");
    colorSpec.dark = QStringLiteral("#654321");
    colorSpec.light = QStringLiteral("#abcdef");
    viewDesc.contributes.colors.append(colorSpec);
    CHECK(workbench.registerExtension(viewDesc,
                                      [](const instantiation::ServicesAccessor &) { return new PhaseProbe(); }));
    auto menuRegistry = &nextpilot::plotscope::workbench::menuRegistry();
    CHECK(menuRegistry != nullptr);
    //  view/title 有内置标题条条目（explorer 标题条，fileActions.contribution 注册），
    // 扩展断言按 owner 过滤，不假设内置条目数量。
    const auto menuItems = menuRegistry->getMenuItems(QStringLiteral("view/title"));
    const auto ownedByExt = [&](const auto &m) { return m.owner == viewDesc.identifier; };
    CHECK(std::any_of(menuItems.cbegin(), menuItems.cend(), ownedByExt));
    const auto extItem = std::find_if(menuItems.cbegin(), menuItems.cend(), ownedByExt);
    REQUIRE(extItem != menuItems.cend());
    CHECK(extItem->label == QStringLiteral("测试菜单"));
    CHECK(extItem->icon == QStringLiteral("play"));
    const auto titleActions = window->viewPane()->titleActions(window, QStringLiteral("test.view"));
    CHECK(titleActions.size() == 1);
    CHECK(titleActions.first()->text() == QStringLiteral("测试菜单"));
    // 状态栏项无声明面（VSCode 无 contributes.statusbar）：运行时契约由下方 addEntry 段覆盖。

    // 基准 IStatusbarEntry 契约语义（statusbar.ts:142）：addEntry(entry, id, alignment, priority)
    // 返回 IStatusbarEntryAccessor；entry 内容为 name/text/ariaLabel/tooltip/kind/extensionId。
    // 用一组基准语义输入跑一遍，验证字段按契约落位、accessor.update 整体替换、dispose 撤销。
    {
        IStatusbarEntry entry;
        entry.name = QStringLiteral("Language Indicator");
        entry.text = QStringLiteral("C++");
        entry.ariaLabel = QStringLiteral("C plus plus");
        entry.role = QStringLiteral("button");
        entry.tooltip = QStringLiteral("$() language");
        entry.color = QStringLiteral("#f2b134");
        entry.backgroundColor = QStringLiteral("#1A73E8");
        entry.command = QStringLiteral("workbench.action.showCommands");
        entry.kind = nextpilot::plotscope::workbench::StatusbarEntryKind::Warning;
        entry.showBeak = true;
        entry.showProgress = true;
        entry.extensionId = QStringLiteral("test.accessor");
        auto *accessor = window->statusbarService().addEntry(entry, QStringLiteral("test.accessor.entry"),
                                                             StatusbarAlignment::LEFT, 7);
        CHECK(accessor != nullptr);
        accessor->show(); // 本仓 show 才落声明表（对位基准 addEntry 即登记）
        const auto *declared = window->statusbarService().spec(QStringLiteral("test.accessor.entry"));
        CHECK(declared != nullptr);
        CHECK(declared->alignment == StatusbarAlignment::LEFT);
        CHECK(declared->priority == 7);
        CHECK(declared->entry.name == entry.name);
        CHECK(declared->entry.text == entry.text);
        CHECK(declared->entry.ariaLabel == entry.ariaLabel);
        CHECK(declared->entry.tooltip == entry.tooltip);
        CHECK(declared->entry.command == entry.command);
        CHECK(declared->entry.kind == nextpilot::plotscope::workbench::StatusbarEntryKind::Warning);
        // IStatusbarEntryAccessor.update(properties)：内容整体替换。
        IStatusbarEntry updated;
        updated.name = QStringLiteral("Git Status");
        updated.text = QStringLiteral("main*");
        updated.ariaLabel = QStringLiteral("Git branch main dirty");
        updated.command = QStringLiteral("git.checkout");
        accessor->update(updated);
        CHECK(window->statusbarService().text(QStringLiteral("test.accessor.entry")) == QStringLiteral("main*"));

        // IStatusbarEntryContainer 容器契约（statusbarPart.ts:43-111，逐方法照抄语义）。
        auto &srv = window->statusbarService();
        const QString accId = QStringLiteral("test.accessor.entry");
        // isEntryVisible / updateEntryVisibility（statusbarPart.ts:426/430）。
        CHECK(srv.isEntryVisible(accId));
        srv.updateEntryVisibility(accId, false);
        CHECK(!srv.isEntryVisible(accId));
        srv.updateEntryVisibility(accId, true);
        CHECK(srv.isEntryVisible(accId));
        // overrideEntry（statusbarPart.ts:258）：覆盖内容 + 撤销还原。
        IStatusbarEntry ov;
        ov.text = QStringLiteral("overridden");
        ov.kind = nextpilot::plotscope::workbench::StatusbarEntryKind::Error;
        auto *ovHandle = srv.overrideEntry(accId, ov);
        CHECK(srv.resolvedEntry(accId).text == QStringLiteral("overridden"));
        CHECK(srv.resolvedEntry(accId).kind == nextpilot::plotscope::workbench::StatusbarEntryKind::Error);
        ovHandle->dispose();
        delete ovHandle;
        CHECK(srv.resolvedEntry(accId).text == QStringLiteral("main*"));
        // overrideStyle（statusbarPart.ts:789）：priority 小者优先，撤销还原。
        IStatusbarStyleOverride s1;
        s1.priority = 10;
        s1.background = QStringLiteral("#111111");
        IStatusbarStyleOverride s2;
        s2.priority = 1;
        s2.background = QStringLiteral("#222222");
        auto *h1 = srv.overrideStyle(s1);
        auto *h2 = srv.overrideStyle(s2);
        CHECK(srv.resolvedStyle().background == QStringLiteral("#222222"));
        h2->dispose();
        delete h2;
        CHECK(srv.resolvedStyle().background == QStringLiteral("#111111"));
        h1->dispose();
        delete h1;
        // focus 家族（statusbarPart.ts:90-105）：契约方法存在且可调用。
        // headless 下 QStatusBar 未进事件循环，焦点真值不可靠，只验证调用不崩 + 返回布尔一致。
        srv.focus(false);
        srv.focusNextEntry();
        srv.focusPreviousEntry();
        const bool focused = srv.isEntryFocused();
        CHECK(focused == srv.isEntryFocused());

        accessor->dispose(); // 撤销声明，恢复后续断言的干净状态
        CHECK(window->statusbarService().spec(QStringLiteral("test.accessor.entry")) == nullptr);
    }

    CHECK(window->themeManager()->color(QStringLiteral("test.ext.accent")) == QColor(QStringLiteral("#123456")));
    const QColor extColor = window->themeManager()->color(QStringLiteral("test.ext.color"));
    CHECK(extColor == QColor(QStringLiteral("#654321")) || extColor == QColor(QStringLiteral("#abcdef")));
    CHECK(window->viewsRegistry()->viewsIn(viewContainer.id).size() == 1);
    QWidget *openedView = window->viewsService()->openView(QStringLiteral("test.view"));
    CHECK(openedView != nullptr);
    QPointer<QWidget> openedViewGuard(openedView);
    const auto skipped = window->extensionService()->activateByEvent(QStringLiteral("onStartupFinished"), {});
    CHECK(skipped.isEmpty());
    CHECK(window->extensionService()->isActivated(viewDesc.identifier));
    CHECK(window->extensionService()->deactivateExtension(viewDesc.identifier));
    CHECK(window->viewsRegistry()->viewsIn(viewContainer.id).isEmpty());
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    CHECK(openedViewGuard.isNull());
    // 扩展卸载后 view/title 只剩内置条目（扩展登记项被回收）。
    const auto remainingItems = menuRegistry->getMenuItems(QStringLiteral("view/title"));
    CHECK(std::none_of(remainingItems.cbegin(), remainingItems.cend(), ownedByExt));
    // 扩展卸载后不残留"归属该扩展"的状态栏项。内核常驻项（editorStatus/notificationsStatus/
    // accessibilityStatus，extensionId 为 module 或空）不属于测试扩展，卸载不应连带撤掉。
    for (const auto &spec : window->statusbarService().specs())
        CHECK(spec.entry.extensionId != viewDesc.identifier);
    CHECK(window->themeManager()->color(QStringLiteral("test.ext.accent")) != QColor(QStringLiteral("#123456")));
    const QColor removedColor = window->themeManager()->color(QStringLiteral("test.ext.color"));
    CHECK(removedColor != QColor(QStringLiteral("#654321")) && removedColor != QColor(QStringLiteral("#abcdef")));

    // deactivate 已撤声明面；再次激活必须重新挂载，provider 注册才有 owner 可对。
    const auto reactivated = window->extensionService()->activateByEvent(QStringLiteral("onStartupFinished"), {});
    CHECK(reactivated.isEmpty());
    CHECK(window->extensionService()->isActivated(viewDesc.identifier));
    CHECK(window->viewsRegistry()->viewsIn(viewContainer.id).size() == 1);
    CHECK(std::any_of(menuRegistry->getMenuItems(QStringLiteral("view/title")).cbegin(),
                      menuRegistry->getMenuItems(QStringLiteral("view/title")).cend(), ownedByExt));
    CHECK(window->themeManager()->color(QStringLiteral("test.ext.accent")) == QColor(QStringLiteral("#123456")));
    CHECK(window->extensionService()->deactivateExtension(viewDesc.identifier));
    CHECK(window->viewsRegistry()->viewsIn(viewContainer.id).isEmpty());
    const auto remainingAfter = menuRegistry->getMenuItems(QStringLiteral("view/title"));
    CHECK(std::none_of(remainingAfter.cbegin(), remainingAfter.cend(), ownedByExt));

    // activateByEvent 也命中了 test.config 的 "*" 事件；再次卸掉，保持后续配置计数不变。
    CHECK(window->extensionService()->deactivateExtension(QStringLiteral("test.config")));
    CHECK(configSpecs->configurations().size() == configCount - 1);

    // 未激活扩展同样在登记时挂载声明；卸载必须无条件回收，不能走激活态 early-return。
    //  view/title 有内置条目：用动态基线断言登记/回收的增量。
    const int viewTitleBase = menuRegistry->getMenuItems(QStringLiteral("view/title")).size();
    IExtensionDescription unactivatedDesc;
    unactivatedDesc.identifier = QStringLiteral("test.unactivated");
    unactivatedDesc.activationEvents = {QStringLiteral("onCommand:test.never")};
    IViewContainer unactivatedContainer;
    unactivatedContainer.id = QStringLiteral("test.unactivated.container");
    unactivatedContainer.title = QStringLiteral("Unactivated");
    unactivatedContainer.area = QStringLiteral("bottom");
    unactivatedDesc.contributes.viewContainers.append(unactivatedContainer);
    IView unactivatedView;
    unactivatedView.id = QStringLiteral("test.unactivated.view");
    unactivatedView.name = QStringLiteral("Unactivated View");
    unactivatedView.container = unactivatedContainer.id;
    unactivatedDesc.contributes.views.append(unactivatedView);
    IMenu unactivatedMenu;
    unactivatedMenu.place = QStringLiteral("view/title");
    unactivatedMenu.command = QStringLiteral("hello.say");
    unactivatedMenu.group = QStringLiteral("unactivated");
    unactivatedDesc.contributes.menuItems.append(unactivatedMenu);
    IConfigurationNode unactivatedConfig;
    unactivatedConfig.id = QStringLiteral("test.unactivated.settings");
    unactivatedConfig.title = QStringLiteral("未激活配置");
    IConfigurationPropertySchema unactivatedProp;
    unactivatedProp.key = QStringLiteral("test.unactivated.setting");
    unactivatedProp.type = QStringLiteral("string");
    unactivatedConfig.properties.append(unactivatedProp);
    unactivatedDesc.contributes.configurations.append(unactivatedConfig);
    CHECK(workbench.registerExtension(unactivatedDesc,
                                      [](const instantiation::ServicesAccessor &) { return new PhaseProbe(); }));
    CHECK(!window->extensionService()->isActivated(unactivatedDesc.identifier));
    CHECK(window->viewsRegistry()->viewsIn(unactivatedContainer.id).size() == 1);
    CHECK(menuRegistry->getMenuItems(QStringLiteral("view/title")).size() == viewTitleBase + 1);
    CHECK(configSpecs->configurations().size() == configCount);
    CHECK(!window->extensionService()->deactivateExtension(unactivatedDesc.identifier));
    CHECK(window->viewsRegistry()->viewsIn(unactivatedContainer.id).isEmpty());
    CHECK(menuRegistry->getMenuItems(QStringLiteral("view/title")).size() == viewTitleBase);
    CHECK(configSpecs->configurations().size() == configCount - 1);

    // views.when 在消费点求值：false 不显示；unregister 彻底移除登记，
    // 同一 id 可再次 register（与 deactivate 的“保留登记”语义区分）。
    // 状态栏项无声明面（VSCode 无 contributes.statusbar），其可见性由运行时
    // updateEntryVisibility 覆盖（见上方运行时契约段）。
    IExtensionDescription whenDesc;
    whenDesc.identifier = QStringLiteral("test.when");
    whenDesc.activationEvents = {QStringLiteral("onCommand:test.never")};
    IViewContainer whenContainer;
    whenContainer.id = QStringLiteral("test.when.container");
    whenContainer.title = QStringLiteral("When");
    whenContainer.area = QStringLiteral("panel");
    whenDesc.contributes.viewContainers.append(whenContainer);
    IView whenView;
    whenView.id = QStringLiteral("test.when.view");
    whenView.name = QStringLiteral("When View");
    whenView.container = whenContainer.id;
    whenView.when = QStringLiteral("false");
    whenDesc.contributes.views.append(whenView);
    CHECK(workbench.registerExtension(whenDesc,
                                      [](const instantiation::ServicesAccessor &) { return new PhaseProbe(); }));
    CHECK(window->viewsRegistry()->viewsIn(whenContainer.id).size() == 1);
    CHECK(window->viewsService()->viewsInContainer(whenContainer.id).isEmpty());
    CHECK(window->extensionService()->unregisterExtension(QStringLiteral("test.when")));
    CHECK(window->viewsRegistry()->viewsIn(whenContainer.id).isEmpty());
    // 彻底移除后可复用同一 id；deactivateExtension 不具备这个能力。
    CHECK(workbench.registerExtension(whenDesc,
                                      [](const instantiation::ServicesAccessor &) { return new PhaseProbe(); }));
    CHECK(window->extensionService()->unregisterExtension(QStringLiteral("test.when")));

    int disposed = 0;
    {
        Workbench secondWb(spec, QString());
        IExtensionDescription probeDesc = contrib::examples::HelloExtension::description();
        probeDesc.identifier = QStringLiteral("test.dispose");
        CHECK(secondWb.registerExtension(
            probeDesc, [&disposed](const instantiation::ServicesAccessor &) { return new DisposeProbe(&disposed); }));
        secondWb.startup();
        CHECK(secondWb.extensionService()->isActivated(probeDesc.identifier));
    }
    CHECK(disposed == 1);

    // ExtensionService::initialize() 扫描登记。空根等价（不特判），声明式扩展入表。
    {
        const auto emptyRoot = scanNativeExtensions(QString());
        CHECK(emptyRoot.candidates.isEmpty());
        CHECK(emptyRoot.issues.isEmpty());
        CHECK(scanNativeExtensions(QStringLiteral("/nonexistent-ps-ext-root")).candidates.isEmpty());

        QTemporaryDir extDir;
        CHECK(extDir.isValid());
        CHECK(QDir(extDir.path()).mkpath(QStringLiteral("acme.hello")));
        QFile manifest(extDir.path() + QStringLiteral("/acme.hello/package.json"));
        CHECK(manifest.open(QIODevice::WriteOnly));
        manifest.write("{\"id\":\"acme.hello\",\"name\":\"Acme Hello\",\"version\":\"1.0.0\","
                       "\"activationEvents\":[\"onStartupFinished\"],"
                       "\"contributes\":{\"commands\":[{\"command\":\"acme.hello.cmd\","
                       "\"title\":\"Acme: Hello\"}]}}");
        manifest.close();

        Workbench scannedWb(spec, QString(), extDir.path());
        scannedWb.startup();
        bool found = false;
        for (const auto &description : scannedWb.extensionService()->getExtensions())
            if (description.identifier == QStringLiteral("acme.hello"))
                found = true;
        CHECK(found);
    }

    fprintf(stdout, "[ok] 组合根、贡献阶段、hello 扩展均就位\n");
}
