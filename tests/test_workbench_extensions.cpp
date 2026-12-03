// minimal 可扩展闭环验收：Workbench 组合根自建容器、贡献阶段顺序、内置扩展激活。
#include "Workbench.h"
#include "parts/views/ViewPane.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "ProductConfiguration.h"
#include "IExtensionService.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workbench/common/views/ViewRegistry.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"
#include "workbench/services/extensions/browser/ExtensionService.h"
#include "workbench/services/extensions/common/ExtensionScanner.h"
#include "workbench/common/include/IEditorService.h"
#include "workbench/contrib/settings/browser/SettingsEditorProvider.h"
#include "workbench/contrib/settings/browser/SettingsEditorWidget.h"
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

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            fprintf(stderr, "[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #cond);                                          \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (0)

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
    PhaseProbe(int *startsOut, bool *sawViewsOut) : startsOut(startsOut), sawViewsOut(sawViewsOut) {}

    void initialize(instantiation::InstantiationService &services) override
    {
        sawViewsAtStart = services.accessor().get(nextpilot::plotscope::workbench::kViewsReadbackId) != nullptr;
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
    ReadyProbe(int *readyOut, bool *sawViewsOut) : readyOut(readyOut), sawViewsOut(sawViewsOut) {}

    void initialize(instantiation::InstantiationService &services) override
    {
        sawViews = services.accessor().get(nextpilot::plotscope::workbench::kViewsReadbackId) != nullptr;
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

    explicit GlobalProbe(int *counter) : initialized(counter) {}

    void initialize(instantiation::InstantiationService &) override
    {
        if (initialized)
            ++(*initialized);
    }
};

int g_globalProbeInitialized = 0;
const bool g_globalProbeRegistered = []() {
    using namespace nextpilot::plotscope;
    workbench::registerWorkbenchContribution2(QStringLiteral("test.global.probe"),
                                              instantiation::SyncDescriptor<workbench::IWorkbenchContribution>(
                                                  []() { return new GlobalProbe(&g_globalProbeInitialized); }),
                                              workbench::LifecyclePhase::Starting);
    return true;
}();

struct DisposeProbe final : workbench::IWorkbenchContribution
{
    int *disposed = nullptr;

    explicit DisposeProbe(int *counter) : disposed(counter) {}

    void initialize(instantiation::InstantiationService &) override {}

    void dispose() override
    {
        if (disposed)
            ++(*disposed);
    }
};

} // namespace

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication qtApp(argc, argv);

    using namespace nextpilot::plotscope::instantiation;
    using namespace nextpilot::plotscope::workbench;

    product::ProductConfiguration spec;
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
        SyncDescriptor<IWorkbenchContribution>([&] { return new PhaseProbe(&startingStarts, &startingSawViews); }),
        LifecyclePhase::Starting));
    CHECK(!contributions->registerWorkbenchContribution(
        QStringLiteral("test.phase.starting"),
        SyncDescriptor<IWorkbenchContribution>([&] { return new PhaseProbe(&startingStarts, &startingSawViews); }),
        LifecyclePhase::Starting));
    CHECK(!contributions->registerWorkbenchContribution(QString(), SyncDescriptor<IWorkbenchContribution>([&] {
                                                            return new PhaseProbe(&startingStarts, &startingSawViews);
                                                        }),
                                                        LifecyclePhase::Starting));
    const auto diagnostics = static_cast<WorkbenchContributionsRegistry *>(contributions)->diagnostics();
    CHECK(diagnostics.join(QStringLiteral("\n"))
              .contains(QStringLiteral("duplicate contribution id test.phase.starting")));
    CHECK(diagnostics.join(QStringLiteral("\n")).contains(QStringLiteral("contribution id is empty")));
    CHECK(contributions->registerWorkbenchContribution(
        QStringLiteral("test.phase.ready"),
        SyncDescriptor<IWorkbenchContribution>([&] { return new ReadyProbe(&readyCount, &readySawViews); }),
        LifecyclePhase::Ready));

    // 外部扩展不允许借用 core/app 命名空间；入口在 startup 前就拒绝。
    ExtensionDescription reserved;
    reserved.identifier = QStringLiteral("core.workbench.files");
    reserved.activationEvents = {QStringLiteral("onStartupFinished")};
    CHECK(!workbench.registerExtension(reserved, {}));
    reserved.identifier = QStringLiteral("app.skeleton");
    CHECK(!workbench.registerExtension(reserved, {}));

    // 非 core id 的外部扩展也不能抢 Settings 的 viewType：core contribution 先 declare。
    ExtensionDescription conflicting;
    conflicting.identifier = QStringLiteral("evil.settings");
    conflicting.activationEvents = {QStringLiteral("onStartupFinished")};
    conflicting.contributes.owner = conflicting.identifier;
    ContributedCustomEditor conflictingEditor;
    conflictingEditor.viewType = settings::SettingsEditorProvider::viewType();
    conflictingEditor.displayName = QStringLiteral("抢注设置");
    conflicting.contributes.customEditors.append(conflictingEditor);
    CHECK(workbench.registerExtension(conflicting, {}));

    ExtensionDescription configDesc;
    configDesc.identifier = QStringLiteral("test.config");
    configDesc.activationEvents = {QStringLiteral("*")};
    ConfigurationNode configSpec;
    configSpec.id = QStringLiteral("test.config");
    configSpec.title = QStringLiteral("测试配置");
    ConfigurationPropertySchema configProp;
    configProp.key = QStringLiteral("test.setting");
    configProp.type = QStringLiteral("string");
    configProp.defaultValue = QStringLiteral("on");
    configSpec.properties.append(configProp);
    configDesc.contributes.configurations.append(configSpec);
    CHECK(workbench.registerExtension(configDesc, [] { return new PhaseProbe(); }));

    CHECK(workbench.registerExtension(contrib::examples::HelloExtension::description(),
                                      contrib::examples::HelloExtension::create));
    workbench.startup();
    auto *window = &workbench;
    // 进程级 registerWorkbenchContribution2 的清单在 Workbench 构造时复制进本地注册表。
    CHECK(g_globalProbeInitialized == 1);

    CHECK(window->services() != nullptr);
    CHECK(window->viewRegistry() != nullptr);
    CHECK(window->viewsService() != nullptr);
    // view provider 由扩展运行层注册；声明 owner 已在 startup 前登记。
    CHECK(window->viewsService()->registerViewProvider(
        QStringLiteral("test.view"),
        [](Workbench &, ICommands &, QWidget *parent) { return new QLabel(QStringLiteral("test"), parent); },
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
    ExtensionDescription directReserved;
    directReserved.identifier = QStringLiteral("core.direct");
    directReserved.isBuiltin = false;
    directReserved.activationEvents = {QStringLiteral("onStartupFinished")};
    CHECK(!directService.registerExtension(directReserved, {}));
    directReserved.identifier = QStringLiteral("app.direct");
    CHECK(!directService.registerExtension(directReserved, {}));
    // 壳视图声明：panel 容器 + output/problems 两个视图；Ribbon 页/组来自壳扩展 contributes。
    const auto containers = window->viewRegistry()->containersOf(QStringLiteral("core.workbench"));
    CHECK(containers.size() == 1);
    CHECK(window->viewRegistry()->viewsIn(QStringLiteral("workbench.panel")).size() == 2);
    CHECK(window->viewRegistry()->customEditorsOf(QStringLiteral("evil.settings")).isEmpty());
    bool settingsOwnerHasView = false;
    for (const auto &editor : window->viewRegistry()->customEditorsOf(QStringLiteral("core.settings")))
        settingsOwnerHasView |= editor.viewType == settings::SettingsEditorProvider::viewType();
    CHECK(settingsOwnerHasView);
    CHECK(window->viewRegistry()->editorProvider(settings::SettingsEditorProvider::viewType()) != nullptr);
    CHECK(ribbonPagesOf(window->extensionService()->getExtensions()).size() >= 3);

    QString error;
    CHECK(window->invokeCommand(QStringLiteral("hello.say"), &error));

    // Settings 贡献：命令、provider、编辑器页签与配置写回必须闭环。
    CHECK(window->editorService() != nullptr);
    CHECK(window->invokeCommand(QStringLiteral("preferences.open"), &error));
    const ResourceRef settingsRef{QStringLiteral("settings:"), QStringLiteral("application/json"),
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
    auto configSpecs = window->services()->accessor().get(kConfigSpecServiceId);
    CHECK(configSpecs != nullptr);
    const auto configCount = configSpecs->configurations().size();
    CHECK(window->extensionService()->deactivateExtension(QStringLiteral("test.config")));
    CHECK(configSpecs->configurations().size() == configCount - 1);

    // manifest 视图声明在扩展登记时自动挂载，反激活时整批撤。
    ExtensionDescription viewDesc;
    viewDesc.identifier = QStringLiteral("test.views");
    viewDesc.activationEvents = {QStringLiteral("onStartupFinished")};
    viewDesc.contributes.owner = viewDesc.identifier;
    ContributedViewContainer viewContainer;
    viewContainer.id = QStringLiteral("test.container");
    viewContainer.title = QStringLiteral("Test");
    viewContainer.area = QStringLiteral("bottom");
    viewDesc.contributes.viewContainers.append(viewContainer);
    ContributedView view;
    view.id = QStringLiteral("test.view");
    view.name = QStringLiteral("Test View");
    view.container = viewContainer.id;
    viewDesc.contributes.views.append(view);
    ContributedMenuItem menuItem;
    menuItem.place = QStringLiteral("view/title");
    menuItem.command = QStringLiteral("hello.say");
    menuItem.group = QStringLiteral("navigation");
    menuItem.label = QStringLiteral("测试菜单");
    menuItem.icon = QStringLiteral("play");
    menuItem.when = QStringLiteral("true");
    menuItem.order = 10;
    viewDesc.contributes.menuItems.append(menuItem);
    StatusbarEntry statusSpec;
    statusSpec.id = QStringLiteral("test.status");
    statusSpec.side = StatusSide::Right;
    statusSpec.text = QStringLiteral("就绪");
    viewDesc.contributes.statuses.append(statusSpec);
    ThemeTokenSpec themeToken;
    themeToken.id = QStringLiteral("test.ext.accent");
    themeToken.fallback = QStringLiteral("#123456");
    viewDesc.contributes.themeTokens.append(themeToken);
    ContributedColor colorSpec;
    colorSpec.id = QStringLiteral("test.ext.color");
    colorSpec.dark = QStringLiteral("#654321");
    colorSpec.light = QStringLiteral("#abcdef");
    viewDesc.contributes.colors.append(colorSpec);
    CHECK(workbench.registerExtension(viewDesc, [] { return new PhaseProbe(); }));
    auto menuRegistry = window->services()->accessor().get(kMenuRegistryServiceId);
    CHECK(menuRegistry != nullptr);
    const auto menuItems = menuRegistry->getMenuItems(QStringLiteral("view/title"));
    CHECK(menuItems.size() == 1);
    CHECK(menuItems.first().owner == viewDesc.identifier);
    CHECK(menuItems.first().label == QStringLiteral("测试菜单"));
    CHECK(menuItems.first().icon == QStringLiteral("play"));
    const auto titleActions = window->viewPane()->titleActions(window, QStringLiteral("test.view"));
    CHECK(titleActions.size() == 1);
    CHECK(titleActions.first()->text() == QStringLiteral("测试菜单"));
    const auto specs = window->statusbarService().specs();
    CHECK(specs.size() == 1);
    CHECK(specs.first().provider == viewDesc.identifier);
    CHECK(window->themeManager()->color(QStringLiteral("test.ext.accent")) == QColor(QStringLiteral("#123456")));
    const QColor extColor = window->themeManager()->color(QStringLiteral("test.ext.color"));
    CHECK(extColor == QColor(QStringLiteral("#654321")) || extColor == QColor(QStringLiteral("#abcdef")));
    CHECK(window->viewRegistry()->viewsIn(viewContainer.id).size() == 1);
    QWidget *openedView = window->viewsService()->openView(QStringLiteral("test.view"));
    CHECK(openedView != nullptr);
    QPointer<QWidget> openedViewGuard(openedView);
    const auto skipped = window->extensionService()->activateByEvent(QStringLiteral("onStartupFinished"), {});
    CHECK(skipped.isEmpty());
    CHECK(window->extensionService()->isActivated(viewDesc.identifier));
    CHECK(window->extensionService()->deactivateExtension(viewDesc.identifier));
    CHECK(window->viewRegistry()->viewsIn(viewContainer.id).isEmpty());
    QCoreApplication::processEvents();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    CHECK(openedViewGuard.isNull());
    CHECK(menuRegistry->getMenuItems(QStringLiteral("view/title")).isEmpty());
    CHECK(window->statusbarService().specs().isEmpty());
    CHECK(window->themeManager()->color(QStringLiteral("test.ext.accent")) != QColor(QStringLiteral("#123456")));
    const QColor removedColor = window->themeManager()->color(QStringLiteral("test.ext.color"));
    CHECK(removedColor != QColor(QStringLiteral("#654321")) && removedColor != QColor(QStringLiteral("#abcdef")));

    // deactivate 已撤声明面；再次激活必须重新挂载，provider 注册才有 owner 可对。
    const auto reactivated = window->extensionService()->activateByEvent(QStringLiteral("onStartupFinished"), {});
    CHECK(reactivated.isEmpty());
    CHECK(window->extensionService()->isActivated(viewDesc.identifier));
    CHECK(window->viewRegistry()->viewsIn(viewContainer.id).size() == 1);
    CHECK(menuRegistry->getMenuItems(QStringLiteral("view/title")).size() == 1);
    CHECK(window->statusbarService().specs().size() == 1);
    CHECK(window->themeManager()->color(QStringLiteral("test.ext.accent")) == QColor(QStringLiteral("#123456")));
    CHECK(window->extensionService()->deactivateExtension(viewDesc.identifier));
    CHECK(window->viewRegistry()->viewsIn(viewContainer.id).isEmpty());
    CHECK(menuRegistry->getMenuItems(QStringLiteral("view/title")).isEmpty());
    CHECK(window->statusbarService().specs().isEmpty());

    // activateByEvent 也命中了 test.config 的 "*" 事件；再次卸掉，保持后续配置计数不变。
    CHECK(window->extensionService()->deactivateExtension(QStringLiteral("test.config")));
    CHECK(configSpecs->configurations().size() == configCount - 1);

    // 未激活扩展同样在登记时挂载声明；卸载必须无条件回收，不能走激活态 early-return。
    ExtensionDescription unactivatedDesc;
    unactivatedDesc.identifier = QStringLiteral("test.unactivated");
    unactivatedDesc.activationEvents = {QStringLiteral("onCommand:test.never")};
    ContributedViewContainer unactivatedContainer;
    unactivatedContainer.id = QStringLiteral("test.unactivated.container");
    unactivatedContainer.title = QStringLiteral("Unactivated");
    unactivatedContainer.area = QStringLiteral("bottom");
    unactivatedDesc.contributes.viewContainers.append(unactivatedContainer);
    ContributedView unactivatedView;
    unactivatedView.id = QStringLiteral("test.unactivated.view");
    unactivatedView.name = QStringLiteral("Unactivated View");
    unactivatedView.container = unactivatedContainer.id;
    unactivatedDesc.contributes.views.append(unactivatedView);
    ContributedMenuItem unactivatedMenu;
    unactivatedMenu.place = QStringLiteral("view/title");
    unactivatedMenu.command = QStringLiteral("hello.say");
    unactivatedMenu.group = QStringLiteral("unactivated");
    unactivatedDesc.contributes.menuItems.append(unactivatedMenu);
    StatusbarEntry unactivatedStatus;
    unactivatedStatus.id = QStringLiteral("test.unactivated.status");
    unactivatedStatus.text = QStringLiteral("未激活");
    unactivatedDesc.contributes.statuses.append(unactivatedStatus);
    ConfigurationNode unactivatedConfig;
    unactivatedConfig.id = QStringLiteral("test.unactivated.settings");
    unactivatedConfig.title = QStringLiteral("未激活配置");
    ConfigurationPropertySchema unactivatedProp;
    unactivatedProp.key = QStringLiteral("test.unactivated.setting");
    unactivatedProp.type = QStringLiteral("string");
    unactivatedConfig.properties.append(unactivatedProp);
    unactivatedDesc.contributes.configurations.append(unactivatedConfig);
    CHECK(workbench.registerExtension(unactivatedDesc, [] { return new PhaseProbe(); }));
    CHECK(!window->extensionService()->isActivated(unactivatedDesc.identifier));
    CHECK(window->viewRegistry()->viewsIn(unactivatedContainer.id).size() == 1);
    CHECK(menuRegistry->getMenuItems(QStringLiteral("view/title")).size() == 1);
    CHECK(window->statusbarService().specs().size() == 1);
    CHECK(configSpecs->configurations().size() == configCount);
    CHECK(!window->extensionService()->deactivateExtension(unactivatedDesc.identifier));
    CHECK(window->viewRegistry()->viewsIn(unactivatedContainer.id).isEmpty());
    CHECK(menuRegistry->getMenuItems(QStringLiteral("view/title")).isEmpty());
    CHECK(window->statusbarService().specs().isEmpty());
    CHECK(configSpecs->configurations().size() == configCount - 1);

    // views.when / statuses.when 在消费点求值：false 不显示；unregister 彻底移除登记，
    // 同一 id 可再次 register（与 deactivate 的“保留登记”语义区分）。
    ExtensionDescription whenDesc;
    whenDesc.identifier = QStringLiteral("test.when");
    whenDesc.activationEvents = {QStringLiteral("onCommand:test.never")};
    ContributedViewContainer whenContainer;
    whenContainer.id = QStringLiteral("test.when.container");
    whenContainer.title = QStringLiteral("When");
    whenContainer.area = QStringLiteral("panel");
    whenDesc.contributes.viewContainers.append(whenContainer);
    ContributedView whenView;
    whenView.id = QStringLiteral("test.when.view");
    whenView.name = QStringLiteral("When View");
    whenView.container = whenContainer.id;
    whenView.when = QStringLiteral("false");
    whenDesc.contributes.views.append(whenView);
    StatusbarEntry whenStatus;
    whenStatus.id = QStringLiteral("test.when.status");
    whenStatus.text = QStringLiteral("不应显示");
    whenStatus.when = QStringLiteral("false");
    whenDesc.contributes.statuses.append(whenStatus);
    CHECK(workbench.registerExtension(whenDesc, [] { return new PhaseProbe(); }));
    CHECK(window->viewRegistry()->viewsIn(whenContainer.id).size() == 1);
    CHECK(window->viewsService()->viewsInContainer(whenContainer.id).isEmpty());
    CHECK(window->statusBar()->findChild<QLabel *>(QStringLiteral("status.item.test.when.status")) == nullptr);
    CHECK(window->extensionService()->unregisterExtension(QStringLiteral("test.when")));
    CHECK(window->viewRegistry()->viewsIn(whenContainer.id).isEmpty());
    CHECK(window->statusbarService().specs().isEmpty());
    // 彻底移除后可复用同一 id；deactivateExtension 不具备这个能力。
    CHECK(workbench.registerExtension(whenDesc, [] { return new PhaseProbe(); }));
    CHECK(window->extensionService()->unregisterExtension(QStringLiteral("test.when")));

    int disposed = 0;
    {
        Workbench secondWb(spec, QString());
        ExtensionDescription probeDesc = contrib::examples::HelloExtension::description();
        probeDesc.identifier = QStringLiteral("test.dispose");
        CHECK(secondWb.registerExtension(probeDesc, [&disposed]() { return new DisposeProbe(&disposed); }));
        secondWb.startup();
        CHECK(secondWb.extensionService()->isActivated(probeDesc.identifier));
    }
    CHECK(disposed == 1);

    // A0-M7o：ExtensionService::initialize() 扫描登记。空根等价（不特判），声明式扩展入表。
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
    return 0;
}
