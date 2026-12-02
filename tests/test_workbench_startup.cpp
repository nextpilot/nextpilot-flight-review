// WorkbenchStarter::startup 最小验收：组合根在 minimal 内，入口不再手工装配。
// 只链 minimal 目标，不碰任何 product/contrib 业务。

#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "ProductConfiguration.h"
#include "InstantiationService.h"
#include "IStatusbarService.h"
#include "IViewsService.h"
#include "IExtensionService.h"
#include "workbench/common/views/ViewRegistry.h"
#include "workbench/services/extensions/common/ExtensionDescription.h"
#include "platform/configuration/common/ConfigurationService.h"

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

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication qtApp(argc, argv);

    nextpilot::plotscope::product::ProductConfiguration spec;
    spec.id = QStringLiteral("startup-test");
    spec.displayName = QStringLiteral("Startup Test");
    spec.workspaceFolder = QStringLiteral("/tmp/ps-workspace-root");

    const QString kExtensionsRoot = QStringLiteral("/tmp/ps-extensions-root");
    nextpilot::plotscope::workbench::WorkbenchStarter starter(spec, QString(), kExtensionsRoot);
    starter.startup();
    auto *window = starter.workbench();

    CHECK(window->windowTitle() == spec.displayName);
    CHECK(window->commandRegistry() != nullptr);
    CHECK(window->commandRegistry()->count() > 0);
    CHECK(window->menuWidget() != nullptr);
    CHECK(window->services() != nullptr);
    CHECK(window->viewsService() != nullptr);
    CHECK(window->editorService() != nullptr);
    CHECK(window->viewRegistry()->provider(QStringLiteral("workbench.panel.output")) != nullptr);
    CHECK(window->viewRegistry()->editorProvider(QStringLiteral("workbench.editor.settings2")) != nullptr);
    // files 是标准内置 contribution：Activity Bar 有且只有 File Explorer 一个入口。
    CHECK(window->viewsService()->containersIn(QStringLiteral("activitybar")).size() == 1);
    // 壳视图声明：panel 一个容器、output/problems 两个视图。
    CHECK(window->viewRegistry()->containersOf(QStringLiteral("core.workbench")).size() == 1);
    CHECK(window->viewRegistry()->viewsIn(QStringLiteral("workbench.panel")).size() == 2);
    // 壳 Ribbon：3 页、8 组；来自内置扩展 contributes，不是工作台硬编码。
    const auto extensions = window->extensionService()->getExtensions();
    CHECK(nextpilot::plotscope::workbench::ribbonPagesOf(extensions).size() == 3);
    CHECK(nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, QStringLiteral("ribbon.page.home")).size() == 1);
    CHECK(nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, QStringLiteral("ribbon.page.file")).size() == 4);
    CHECK(nextpilot::plotscope::workbench::ribbonGroupsOf(extensions, QStringLiteral("ribbon.page.view")).size() == 3);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::kConfigurationServiceId) != nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::kStatusbarServiceId) != nullptr);
    // A0-M7h：组合根必须把五个 platform 服务注册到容器，且类型化取用成功。
    auto *workspace = window->services()->accessor().get(nextpilot::plotscope::workbench::kWorkspaceServiceId);
    auto *environment = window->services()->accessor().get(nextpilot::plotscope::workbench::kEnvironmentServiceId);
    CHECK(workspace != nullptr);
    CHECK(environment != nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::kNotificationServiceId) != nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::kDialogServiceId) != nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::kTelemetryServiceId) != nullptr);
    // A0-M7h 消费端接线证据：入口注入的工作区/扩展目录真实流进服务，被消费方按同一份事实取用。
    CHECK(workspace->workspaceFolders() == QStringList{spec.workspaceFolder});
    CHECK(workspace->rootPath() == spec.workspaceFolder);
    CHECK(environment->extensionsDir() == kExtensionsRoot);

    QString commandError;
    const bool commandOk = window->invokeCommand(QStringLiteral("theme.toggle"), &commandError);
    if (!commandOk)
        fprintf(stderr, "[FAIL] invokeCommand theme.toggle: %s\n", qPrintable(commandError));
    CHECK(commandOk);

    fprintf(stdout, "[ok] WorkbenchStarter::startup 命令层与部件就位\n");
    return 0;
}
