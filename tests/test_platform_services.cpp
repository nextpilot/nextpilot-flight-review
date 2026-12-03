// A0-M7h：五个 platform 服务面的契约验收。
// 验证口径：接口行为 + typeTag + 类型化 accessor 取用；通过信号订阅验证通知（对位官方
// onDidAddNotification），不在 platform 层暴露 history/events/requests 等测试接缝 API。
// 采用自检式（自带 main + CHECK 宏），不依赖 doctest——与 test_workbench_startup 同口径，
// 避免 clang-tidy 增量门禁在 PS_BUILD_TESTS=OFF 配置下找不到 doctest 头而误报。
#include "InstantiationService.h"

#include <memory>
#include "workspace/WorkspaceService.h"
#include "environment/EnvironmentService.h"
#include "notification/NotificationService.h"
#include "dialogs/DialogService.h"
#include "telemetry/NullTelemetryService.h"

#include <QCoreApplication>
#include <QList>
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
using nextpilot::plotscope::instantiation::ServiceCollection;
using nextpilot::plotscope::instantiation::ServiceIdentifier;
using nextpilot::plotscope::instantiation::ServiceTypeTag;

static void testWorkspace()
{
    using namespace nextpilot::plotscope::workspace;
    CHECK(ServiceTypeTag<IWorkspaceContextService>::value() == "vscode.workspace");

    WorkspaceService empty;
    CHECK(empty.isEmpty());
    CHECK(empty.rootPath().isEmpty());

    WorkspaceService ws({"/a/b/", "/a/b", "/c", ""});
    CHECK(ws.workspaceFolders() == QStringList({"/a/b", "/c"})); // 构造时规范化：去尾斜杠 + 去重 + 去空
    CHECK(ws.isMultiRoot());
    CHECK(ws.rootPath().isEmpty());
    CHECK(ws.indexOf("/c") == 1);
    CHECK(ws.indexOf("/missing") == -1);

    WorkspaceService single({"/single"});
    CHECK(!single.isMultiRoot());
    CHECK(single.rootPath() == "/single");
}

static void testEnvironment()
{
    using namespace nextpilot::plotscope::environment;
    EnvironmentService env(
        EnvironmentService::Options{QStringLiteral("/app"), QStringLiteral("/data"), QStringLiteral("/ext"), true});
    CHECK(env.appRoot() == "/app");
    CHECK(env.userDataDir() == "/data");
    CHECK(env.extensionsDir() == "/ext");
    CHECK(env.isDevelopment());
    CHECK(ServiceTypeTag<IEnvironmentService>::value() == "vscode.environment");
}

static void testNotification()
{
    using namespace nextpilot::plotscope::notification;
    NotificationService ns;
    // 订阅信号收集通知（官方 onDidAddNotification 的 Qt 对位），不依赖内部历史查询。
    QList<Notification> received;
    QObject::connect(&ns, &NotificationService::didNotify, [&](const Notification &n) { received.append(n); });

    ns.info("i");
    ns.warn("w", "src");
    ns.error("e");
    ns.status("s");
    CHECK(received.size() == 4);
    CHECK(received.at(0).severity == Severity::Info);
    CHECK(received.at(1).severity == Severity::Warning);
    CHECK(received.at(1).source == "src");
    CHECK(received.at(2).severity == Severity::Error);
    CHECK(received.at(3).message == "s");
    CHECK(received.at(3).source == "status"); // status 走独立方法，落 source=status
    CHECK(received.at(3).severity == Severity::Info);
    CHECK(received.at(3).timestampMs > 0);
    CHECK(ServiceTypeTag<INotificationService>::value() == "vscode.notification");
}

static void testDialogs()
{
    using namespace nextpilot::plotscope::dialogs;
    DialogService dlg;
    // headless 契约：confirm 恒安全默认 false，show/info/warn/error 为 no-op（不崩即可）。
    CHECK(!dlg.confirm("sure?"));
    CHECK(!dlg.confirm("say yes", "title"));
    dlg.info("hello");
    dlg.warn("w2");
    dlg.error("e2");
    dlg.show("raw", DialogSeverity::Warning);
    CHECK(ServiceTypeTag<IDialogService>::value() == "vscode.dialogs");
}

static void testTelemetry()
{
    using namespace nextpilot::plotscope::telemetry;
    NullTelemetryService tm;
    // noop 契约：level 恒 Off，publicLog 无副作用（不崩即可）；注入属性不应改变级别。
    CHECK(tm.telemetryLevel() == TelemetryLevel::Off);
    tm.publicLog("a", {{"k", "v"}}, {{"ms", 1.5}});
    tm.publicLog("b");
    CHECK(tm.telemetryLevel() == TelemetryLevel::Off);
    CHECK(ServiceTypeTag<ITelemetryService>::value() == "vscode.telemetry");
}

static void testAccessorIntegration()
{
    using namespace nextpilot::plotscope;
    workspace::WorkspaceService ws;
    environment::EnvironmentService env(environment::EnvironmentService::Options{});
    notification::NotificationService ns;
    dialogs::DialogService dlg;
    telemetry::NullTelemetryService tm;

    ServiceIdentifier<workspace::IWorkspaceContextService> kWorkspace{"vscode.workspace"};
    ServiceIdentifier<environment::IEnvironmentService> kEnvironment{"vscode.environment"};
    ServiceIdentifier<notification::INotificationService> kNotification{"vscode.notification"};
    ServiceIdentifier<dialogs::IDialogService> kDialogs{"vscode.dialogs"};
    ServiceIdentifier<telemetry::ITelemetryService> kTelemetry{"vscode.telemetry"};

    // 对位基准：注册只在集合上 `set(id, instance)`，容器构造只登记自身。
    auto collection = std::make_shared<ServiceCollection>();
    collection->set(kWorkspace, static_cast<workspace::IWorkspaceContextService *>(&ws));
    collection->set(kEnvironment, static_cast<environment::IEnvironmentService *>(&env));
    collection->set(kNotification, static_cast<notification::INotificationService *>(&ns));
    collection->set(kDialogs, static_cast<dialogs::IDialogService *>(&dlg));
    collection->set(kTelemetry, static_cast<telemetry::ITelemetryService *>(&tm));

    InstantiationService services(collection);

    auto a = services.accessor();
    CHECK(a.get(kWorkspace) == static_cast<workspace::IWorkspaceContextService *>(&ws));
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
