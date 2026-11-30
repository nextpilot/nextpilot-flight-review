// minimal 可扩展闭环验收：组合根自建容器、贡献阶段顺序、内置扩展激活。
#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "ProductConfiguration.h"
#include "IExtensionService.h"
#include "workbench/common/contributions/WorkbenchContributionsRegistry.h"
#include "workbench/common/views/ViewRegistry.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"
#include "workbench/common/include/IEditorService.h"
#include "workbench/contrib/settings/browser/SettingsEditorWidget.h"
#include "HelloExtension.h"

#include <QApplication>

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
    int readies = 0;
    bool sawViewsAtStart = false;

    void initialize(instantiation::InstantiationService &services) override
    {
        if (services.accessor().get(nextpilot::plotscope::workbench::kViewsReadbackId))
            sawViewsAtStart = true;
        ++starts;
    }
};

struct ReadyProbe final : workbench::IWorkbenchContribution
{
    int ready = 0;
    bool sawViews = false;

    void initialize(instantiation::InstantiationService &services) override
    {
        sawViews = services.accessor().get(nextpilot::plotscope::workbench::kViewsReadbackId) != nullptr;
        ++ready;
    }
};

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

    WorkbenchStarter starter(spec, QString());
    auto *contributions = starter.contributions();
    CHECK(contributions != nullptr);

    auto *starting = new PhaseProbe();
    auto *ready = new ReadyProbe();
    contributions->registerWorkbenchContribution(
        SyncDescriptor<IWorkbenchContribution>([starting]() { return starting; }), LifecyclePhase::Starting);
    contributions->registerWorkbenchContribution(SyncDescriptor<IWorkbenchContribution>([ready]() { return ready; }),
                                                 LifecyclePhase::Ready);

    CHECK(starter.registerExtension(contrib::examples::HelloExtension::description(),
                                    contrib::examples::HelloExtension::create));
    starter.startup();
    auto *window = starter.workbench();

    CHECK(window->services() != nullptr);
    CHECK(window->viewRegistry() != nullptr);
    CHECK(window->viewsService() != nullptr);
    CHECK(starting->starts == 1);
    CHECK(!starting->sawViewsAtStart);
    CHECK(ready->ready == 1);
    CHECK(ready->sawViews);
    CHECK(window->extensionService() != nullptr);
    CHECK(window->extensionService()->isActivated(QStringLiteral("example.hello")));
    CHECK(window->extensionService()->isActivated(QStringLiteral("core.workbench.shell")));
    // 壳视图声明：sidebar/panel 容器 + output/diagnostics 两个视图；Ribbon 页/组来自壳扩展 contributes。
    const auto containers = window->viewRegistry()->containersOf(QStringLiteral("core.workbench"));
    CHECK(containers.size() == 2);
    CHECK(window->viewRegistry()->viewsIn(QStringLiteral("workbench.panel")).size() == 2);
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
    CHECK(settingsWidget->visibleSettingCount() > 0);
    settingsWidget->setSettingValue(QStringLiteral("app/theme"), QStringLiteral("dark"));
    CHECK(window->configuration().value(QStringLiteral("app/theme")).toString() == QStringLiteral("dark"));

    int disposed = 0;
    {
        WorkbenchStarter second(spec, QString());
        ExtensionDescription probeDesc = contrib::examples::HelloExtension::description();
        probeDesc.identifier = QStringLiteral("test.dispose");
        CHECK(second.registerExtension(probeDesc, [&disposed]() { return new DisposeProbe(&disposed); }));
        second.startup();
        CHECK(second.extensionService()->isActivated(probeDesc.identifier));
    }
    CHECK(disposed == 1);

    fprintf(stdout, "[ok] 组合根、贡献阶段、hello 扩展均就位\n");
    return 0;
}
