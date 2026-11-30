// WorkbenchStarter::startup 最小验收：组合根在 minimal 内，入口不再手工装配。
// 只链 minimal 目标，不碰任何 product/contrib 业务。

#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "workbench/common/include/WorkbenchServiceIds.h"
#include "ProductConfiguration.h"
#include "InstantiationService.h"
#include "IStatusbarService.h"
#include "IViewsService.h"
#include "configuration/ConfigurationService.h"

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

    nextpilot::plotscope::workbench::WorkbenchStarter starter(spec, QString());
    starter.startup();
    auto *window = starter.workbench();

    CHECK(window->windowTitle() == spec.displayName);
    CHECK(window->commandRegistry() != nullptr);
    CHECK(window->commandRegistry()->count() > 0);
    CHECK(window->menuWidget() != nullptr);
    CHECK(window->services() != nullptr);
    CHECK(window->viewsService() != nullptr);
    CHECK(window->viewRegistry()->provider(QStringLiteral("workbench.panel.output")) != nullptr);
    CHECK(!window->viewsService()->containersIn(QStringLiteral("activitybar")).isEmpty());
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::kConfigurationServiceId) != nullptr);
    CHECK(window->services()->accessor().get(nextpilot::plotscope::workbench::kStatusbarServiceId) != nullptr);

    QString commandError;
    const bool commandOk = window->invokeCommand(QStringLiteral("theme.toggle"), &commandError);
    if (!commandOk)
        fprintf(stderr, "[FAIL] invokeCommand theme.toggle: %s\n", qPrintable(commandError));
    CHECK(commandOk);

    fprintf(stdout, "[ok] WorkbenchStarter::startup 命令层与部件就位\n");
    return 0;
}
