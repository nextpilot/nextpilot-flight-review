// A0-M7h：五个 VSCode platform 服务面的契约验收。
// 每个服务测：接口行为 + 有界性 + 默认值 + typeTag；另测类型化 accessor 取用。
// 采用自检式（自带 main + CHECK 宏），不依赖 doctest——与 test_workbench_startup 同口径，
// 避免 clang-tidy 增量门禁在 PS_BUILD_TESTS=OFF 配置下找不到 doctest 头而误报。
#include "InstantiationService.h"
#include "workspace/WorkspaceService.h"
#include "environment/EnvironmentService.h"
#include "notification/NotificationService.h"
#include "dialogs/HeadlessDialogService.h"
#include "telemetry/NoopTelemetryService.h"

#include <QCoreApplication>
#include <QString>
#include <QStringList>

#include <cstdio>
#include <cstdlib>

#define CHECK(cond)                                                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(cond))                                                                                                   \
        {                                                                                                              \
            std::fprintf(stderr, "[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #cond);                                     \
            std::exit(1);                                                                                              \
        }                                                                                                              \
    } while (0)

using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::instantiation::ServiceIdentifier;
using nextpilot::plotscope::instantiation::ServiceTypeTag;

static void testWorkspace()
{
    using namespace nextpilot::plotscope::workspace;
    WorkspaceService ws;
    CHECK(ws.isEmpty());
    CHECK(ws.rootUri().isEmpty());

    int changeCount = 0;
    QObject::connect(&ws, &WorkspaceService::didChangeWorkspaceFolders, [&](const QStringList &) { ++changeCount; });

    ws.setWorkspaceFolders({"/a/b/", "/a/b", "/c", ""});
    CHECK(ws.workspaceFolders() == QStringList({"/a/b", "/c"})); // 去尾斜杠 + 去重 + 去空
    CHECK(changeCount == 1);
    CHECK(ws.isMultiRoot());
    CHECK(ws.rootUri().isEmpty());
    CHECK(ws.indexOf("/c") == 1);
    CHECK(ws.indexOf("/missing") == -1);

    ws.setWorkspaceFolders({"/a/b", "/c"}); // 无变化不重复发信号
    CHECK(changeCount == 1);

    ws.setWorkspaceFolders({"/single"});
    CHECK(!ws.isMultiRoot());
    CHECK(ws.rootUri() == "/single");

    CHECK(ServiceTypeTag<IWorkspaceService>::value() == "vscode.workspace");
}

static void testEnvironment()
{
    using namespace nextpilot::plotscope::environment;
    EnvironmentService env(EnvironmentService::Options{QStringLiteral("/app"), QStringLiteral("/data"),
                                                       QStringLiteral("/ext"), QString(), QStringLiteral("1.2.3"),
                                                       true});
    CHECK(env.appRoot() == "/app");
    CHECK(env.userDataDir() == "/data");
    CHECK(env.extensionsDir() == "/ext");
    CHECK(env.appName() == "PlotScope"); // 空名回落默认
    CHECK(env.appVersion() == "1.2.3");
    CHECK(env.isDevelopment());
    CHECK(ServiceTypeTag<IEnvironmentService>::value() == "vscode.environment");
}

static void testNotification()
{
    using namespace nextpilot::plotscope::notification;
    NotificationService ns(3);
    int notifyCount = 0;
    QObject::connect(&ns, &NotificationService::didNotify, [&](const Notification &) { ++notifyCount; });

    ns.notifyInfo("i");
    ns.notifyWarn("w", "src");
    ns.notifyError("e");
    ns.notifyStatus("s");
    CHECK(notifyCount == 4);
    CHECK(ns.history().size() == 3);            // 容量 3
    CHECK(ns.history().first().message == "w"); // 最早的 i 被挤掉
    CHECK(ns.history().last().severity == Severity::Status);
    CHECK(ns.history().last().timestampMs > 0);
    CHECK(ns.history().at(0).source == "src");

    ns.clearHistory();
    CHECK(ns.history().isEmpty());
    CHECK(ServiceTypeTag<INotificationService>::value() == "vscode.notification");
}

static void testDialogs()
{
    using namespace nextpilot::plotscope::dialogs;
    HeadlessDialogService dlg(2);
    CHECK(!dlg.confirm("sure?")); // 默认安全值
    dlg.info("hello");

    bool invoked = false;
    dlg.setConfirmHandler([&](const QString &m, const QString &) {
        invoked = true;
        return m.contains("yes");
    });
    CHECK(dlg.confirm("say yes"));
    CHECK(invoked);

    CHECK(dlg.requests().last().confirmed); // confirm 记录 confirmed=true
    dlg.warn("w2");
    dlg.error("e2");
    CHECK(dlg.requests().size() == 2);       // 容量 2
    CHECK(!dlg.requests().last().confirmed); // 最后是 show 类，confirmed=false
    dlg.clearRequests();
    CHECK(dlg.requests().isEmpty());
    CHECK(ServiceTypeTag<IDialogService>::value() == "vscode.dialogs");
}

static void testTelemetry()
{
    using namespace nextpilot::plotscope::telemetry;
    NoopTelemetryService tm(2);
    CHECK(!tm.isOptedIn());

    int sinkCalls = 0;
    tm.setSink([&](const TelemetryEvent &) { ++sinkCalls; });

    tm.sendTelemetryEvent("a", {{"k", "v"}}, {{"ms", 1.5}});
    tm.sendTelemetryEvent("b");
    tm.sendTelemetryEvent("c");
    CHECK(tm.events().size() == 2);
    CHECK(tm.events().first().name == "b"); // "a" 被容量挤掉
    CHECK(tm.droppedCount() == 1);
    CHECK(sinkCalls == 3);
    tm.clearEvents();
    tm.sendTelemetryEvent("with-data", {{"k", "v"}}, {{"ms", 1.5}});
    CHECK(tm.events().last().properties.value("k") == "v");
    CHECK(tm.events().last().measurements.value("ms") == 1.5);
    tm.clearEvents();
    CHECK(tm.events().isEmpty());
    CHECK(ServiceTypeTag<ITelemetryService>::value() == "vscode.telemetry");
}

static void testAccessorIntegration()
{
    using namespace nextpilot::plotscope;
    workspace::WorkspaceService ws;
    environment::EnvironmentService env(environment::EnvironmentService::Options{});
    notification::NotificationService ns;
    dialogs::HeadlessDialogService dlg;
    telemetry::NoopTelemetryService tm;

    InstantiationService services;
    auto reg = [&](const QString &id, void *instance, const QString &tag) {
        services.registerSingleton(id, instance, "platform", 1, tag);
    };
    reg(QStringLiteral("vscode.workspace"), static_cast<workspace::IWorkspaceService *>(&ws),
        ServiceTypeTag<workspace::IWorkspaceService>::value());
    reg(QStringLiteral("vscode.environment"), static_cast<environment::IEnvironmentService *>(&env),
        ServiceTypeTag<environment::IEnvironmentService>::value());
    reg(QStringLiteral("vscode.notification"), static_cast<notification::INotificationService *>(&ns),
        ServiceTypeTag<notification::INotificationService>::value());
    reg(QStringLiteral("vscode.dialogs"), static_cast<dialogs::IDialogService *>(&dlg),
        ServiceTypeTag<dialogs::IDialogService>::value());
    reg(QStringLiteral("vscode.telemetry"), static_cast<telemetry::ITelemetryService *>(&tm),
        ServiceTypeTag<telemetry::ITelemetryService>::value());

    ServiceIdentifier<workspace::IWorkspaceService> kWorkspace{"vscode.workspace"};
    ServiceIdentifier<environment::IEnvironmentService> kEnvironment{"vscode.environment"};
    ServiceIdentifier<notification::INotificationService> kNotification{"vscode.notification"};
    ServiceIdentifier<dialogs::IDialogService> kDialogs{"vscode.dialogs"};
    ServiceIdentifier<telemetry::ITelemetryService> kTelemetry{"vscode.telemetry"};

    auto a = services.accessor();
    CHECK(a.get(kWorkspace) == static_cast<workspace::IWorkspaceService *>(&ws));
    CHECK(a.get(kEnvironment) == static_cast<environment::IEnvironmentService *>(&env));
    CHECK(a.get(kNotification) == static_cast<notification::INotificationService *>(&ns));
    CHECK(a.get(kDialogs) == static_cast<dialogs::IDialogService *>(&dlg));
    CHECK(a.get(kTelemetry) == static_cast<telemetry::ITelemetryService *>(&tm));
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    testWorkspace();
    testEnvironment();
    testNotification();
    testDialogs();
    testTelemetry();
    testAccessorIntegration();
    std::printf("[platform-services] all checks passed\n");
    return 0;
}
