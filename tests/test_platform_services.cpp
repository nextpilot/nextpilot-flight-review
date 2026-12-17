// 五个 platform 服务面的契约验收。
// 验证口径：接口行为 + typeTag + 类型化 accessor 取用；通过信号订阅验证通知（对位官方
// onDidAddNotification），不在 platform 层暴露 history/events/requests 等测试接缝 API。
// 采用自检式（自带 main + CHECK 宏），不依赖 doctest——与 test_workbench_startup 同口径，
// 避免 clang-tidy 增量门禁在 PS_BUILD_TESTS=OFF 配置下找不到 doctest 头而误报。
#include "platform/instantiation/common/instantiationService.h"

#include <memory>
#include "platform/workspace/common/workspace.h"
#include "workbench/services/configuration/browser/configurationService.h"
#include "platform/environment/common/environment.h"
#include "platform/environment/common/environmentService.h"
#include "platform/notification/common/notification.h"
#include "workbench/services/notification/common/notificationService.h"
#include "platform/storage/common/storage.h"
#include "platform/storage/node/storageService.h"
#include "platform/dialogs/common/dialogs.h"
#include "workbench/services/dialogs/common/dialogService.h"
#include "platform/telemetry/common/telemetry.h"
#include "platform/telemetry/common/telemetryUtils.h"
#include "platform/log/common/fileLog.h"
#include "platform/log/common/logService.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QList>
#include <QString>
#include <QTemporaryDir>
#include <QStringList>
#include <QTemporaryDir>

#include <cstdio>
#include <cstdlib>

#include "doctest_compat.h"

using nextpilot::plotscope::instantiation::InstantiationService;
using nextpilot::plotscope::instantiation::ServiceCollection;
using nextpilot::plotscope::instantiation::ServiceIdentifier;
using nextpilot::plotscope::instantiation::ServiceTypeTag;

static void testWorkspace()
{
    using namespace nextpilot::plotscope::workspace;
    CHECK(ServiceTypeTag<IWorkspaceContextService>::value() == "contextService");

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

    // --- 基准 1:1 契约：WorkbenchState / IWorkspace / IWorkspaceFolder / 变更事件 ---
    CHECK(empty.getWorkbenchState() == WorkbenchState::EMPTY);
    CHECK(single.getWorkbenchState() == WorkbenchState::FOLDER);
    CHECK(ws.getWorkbenchState() == WorkbenchState::WORKSPACE);
    CHECK(!empty.hasWorkspaceData());
    CHECK(single.hasWorkspaceData());

    // IWorkspaceFolder.toResource 对位基准 joinPath。
    IWorkspaceFolder folder;
    folder.uri = QStringLiteral("/proj/src");
    folder.name = QStringLiteral("src");
    folder.index = 2;
    CHECK(folder.toResource(QStringLiteral("main.cpp")) == QStringLiteral("/proj/src/main.cpp"));

    IWorkspace full = ws.getWorkspace();
    CHECK(full.folders.size() == 2);
    CHECK(full.folders.at(0).uri == QStringLiteral("/a/b"));
    CHECK(full.folders.at(0).name == QStringLiteral("b"));
    CHECK(full.folders.at(1).index == 1);

    // getWorkspaceFolder 最长前缀命中（多根取最具体根）。
    WorkspaceService multi({"/proj", "/proj/sub"});
    auto hit = multi.getWorkspaceFolder(QStringLiteral("/proj/sub/a.txt"));
    CHECK(hit.has_value());
    CHECK(hit.has_value() && hit->uri == QStringLiteral("/proj/sub"));
    CHECK(multi.isInsideWorkspace(QStringLiteral("/proj/other")));
    CHECK(!multi.isInsideWorkspace(QStringLiteral("/elsewhere")));
    CHECK(multi.isCurrentWorkspace(QStringLiteral("/proj")));

    // 变更事件：will 先于 did、added/removed diff 正确、state 变化才 fire。
    int willCount = 0, didCount = 0, stateCount = 0, nameCount = 0;
    IWorkspaceFoldersChangeEvent lastDiff;
    multi.onWillChangeWorkspaceFolders()([&](const IWorkspaceFoldersWillChangeEvent &) { ++willCount; });
    multi.onDidChangeWorkspaceFolders()([&](const IWorkspaceFoldersChangeEvent &e) {
        ++didCount;
        lastDiff = e;
    });
    multi.onDidChangeWorkbenchState()([&](const WorkbenchState &) { ++stateCount; });
    multi.onDidChangeWorkspaceName()([&]() { ++nameCount; });
    CHECK(!multi.setFolders({"/proj", "/proj/sub"})); // 相同集合不触发
    CHECK(willCount == 0 && didCount == 0);
    CHECK(multi.setFolders({"/proj"})); // 多根→单根：移除 /proj/sub
    CHECK(willCount == 1 && didCount == 1);
    CHECK(stateCount == 1); // WORKSPACE→FOLDER
    CHECK(lastDiff.removed.size() == 1);
    CHECK(lastDiff.removed.at(0).uri == QStringLiteral("/proj/sub"));
    CHECK(lastDiff.added.isEmpty());
    CHECK(nameCount == 1);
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
    CHECK(ServiceTypeTag<IEnvironmentService>::value() == "environmentService");
}

static void testNotification()
{
    using namespace nextpilot::plotscope::notification;
    NotificationService ns;
    // 订阅信号收集通知（官方 onDidAddNotification 的 Qt 对位），不依赖内部历史查询。
    QList<INotification> received;
    QObject::connect(&ns, &NotificationService::didNotify, [&](const INotification &n) { received.append(n); });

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
    CHECK(ServiceTypeTag<INotificationService>::value() == "notificationService");

    // 1:1 契约：NotificationPriority / sticky / filter（对位基准 notification.ts）。
    INotification urgent;
    urgent.severity = Severity::Warning;
    urgent.message = QStringLiteral("紧急");
    urgent.priority = NotificationPriority::Urgent;
    urgent.sticky = true;
    auto handle = ns.notify(urgent);
    CHECK(handle != nullptr);
    CHECK(handle->visible());
    CHECK(!ns.model().notifications().isEmpty());

    // handle 的 update*/progress/close（对位 INotificationHandle）。
    handle->updateSeverity(Severity::Error);
    handle->updateMessage(QStringLiteral("已更新"));
    handle->progress().total(100);
    handle->progress().worked(40);
    bool closed = false;
    auto closeSub = handle->onDidClose([&]() { closed = true; });
    CHECK(closeSub != nullptr);
    handle->close();
    CHECK(closed);

    // filter：setFilter/getFilter/getFilters/removeFilter/onDidChangeFilter。
    int filterEvents = 0;
    auto filterSub = ns.onDidChangeFilter([&]() { ++filterEvents; });
    CHECK(filterSub != nullptr);
    ns.setFilter(NotificationsFilter::Error);
    CHECK(ns.getFilter() == NotificationsFilter::Error);
    CHECK(filterEvents >= 1);
    INotificationSourceFilter sf;
    sf.source = {QStringLiteral("ext.a"), QStringLiteral("扩展 A")};
    sf.filter = NotificationsFilter::Off;
    ns.setFilter(sf);
    CHECK(ns.getFilter(&sf.source) == NotificationsFilter::Off);
    CHECK(ns.getFilters().size() == 1);
    ns.removeFilter(QStringLiteral("ext.a"));
    CHECK(ns.getFilters().isEmpty());
    filterSub->dispose();

    // prompt：choices → actions（对位基准 prompt），run 回调触发。
    // choice 用基准具名类型 IPromptChoice 构造（label/run/isSecondary）。
    int chosen = 0;
    IPromptChoice confirm;
    confirm.label = QStringLiteral("确定");
    confirm.run = [&]() { chosen = 1; };
    auto pH = ns.prompt(Severity::Warning, QStringLiteral("选择"), {confirm});
    CHECK(pH != nullptr);
    const auto &last = ns.model().notifications().last()->data();
    CHECK(last.actions.primary.size() == 1);
    last.actions.primary.first().run();
    CHECK(chosen == 1);

    // 1:1 契约：IStatusHandle —— status() 返回真实句柄，close() 清状态消息（对位基准 IStatusHandle.close）。
    auto statusHandle = ns.status(QStringLiteral("status-handle"));
    CHECK(statusHandle != nullptr);
    CHECK(ns.model().statusMessage() != nullptr);
    statusHandle->close();
    statusHandle->close(); // 幂等
    CHECK(ns.model().statusMessage() == nullptr);

    // 1:1 契约：neverShowAgain 整族（NeverShowAgainScope / INeverShowAgainOptions / 持久化去重）。
    // 用真实 StorageService（SQLite）验证"选过一次后不再显示"整条链路。
    using namespace nextpilot::plotscope::storage;
    QTemporaryDir dir;
    CHECK(dir.isValid());
    {
        // 对位基准装配：默认 profile（User/globalStorage/）+ 空窗口工作区（workspace.ts:156）。
        IUserDataProfile profile;
        profile.id = QString::fromLatin1(DEFAULT_PROFILE_ID);
        profile.globalStorageHome = dir.path() + QStringLiteral("/User/globalStorage/");
        IAnyWorkspaceIdentifier workspace;
        workspace.id = QString::fromLatin1(EMPTY_WINDOW_WORKSPACE_ID);
        StorageService storage(dir.path(), profile, workspace);
        NotificationService persisted(&storage);
        // NoOp 分支提前返回、不发 didNotify；用计数统一验证 notify/prompt 的去重。
        int notifyCount = 0;
        QObject::connect(&persisted, &NotificationService::didNotify, [&](const INotification &) { ++notifyCount; });

        INotification once;
        once.severity = Severity::Info;
        once.message = QStringLiteral("只显示一次");
        once.neverShowAgain =
            INeverShowAgainOptions{QStringLiteral("once.id"), false, NeverShowAgainScope::Application};
        auto h1 = persisted.notify(once);
        CHECK(h1 != nullptr);
        CHECK(notifyCount == 1);
        // 首条通知带 "Don't Show Again" primary 动作（排最前）。
        // 注意：run() 会 close 通知并令 model 回收 item，故先拷贝 action 再调用，
        // 避免持有已释放 item 的引用（对位 Qt 通知关闭即回收的生命周期）。
        const auto data = persisted.model().notifications().last()->data();
        CHECK(!data.actions.primary.isEmpty());
        CHECK(data.actions.primary.first().label == QStringLiteral("Don't Show Again"));
        auto neverAction = data.actions.primary.first();
        // 点击动作 → 关通知 + 把选择持久化到 SQLite。
        neverAction.run();

        // 再次 notify 同一 id → 命中 storage，返回 NoOpNotification（不发 didNotify）。
        auto h2 = persisted.notify(once);
        CHECK(h2 != nullptr);
        CHECK(notifyCount == 1); // NoOp：未真正显示

        // prompt 路径同样去重：已 dismissed → NoOp（不发 didNotify）。
        IPromptOptions popts;
        popts.neverShowAgain =
            INeverShowAgainOptions{QStringLiteral("once.id"), false, NeverShowAgainScope::Application};
        IPromptChoice go;
        go.label = QStringLiteral("Go");
        go.run = []() {};
        auto ph = persisted.prompt(Severity::Warning, QStringLiteral("p"), {go}, popts);
        CHECK(ph != nullptr);
        CHECK(notifyCount == 1); // NoOp：未真正显示
    }
}

static void testDialogs()
{
    using namespace nextpilot::plotscope::dialogs;
    DialogService dlg;
    // headless 契约：无 UI handler 时 confirm 安全默认 false（对位基准 skipDialogs 的安全侧）。
    CHECK(!dlg.confirm("sure?").confirmed);
    CHECK(!dlg.confirm("say yes", "title").confirmed);
    dlg.info("hello");
    dlg.warn("w2");
    dlg.error("e2");
    dlg.show("raw", Severity::Warning);

    // 1:1 契约：结构化 IConfirmation / IConfirmationResult + checkbox 回传。
    IConfirmation c;
    c.message = QStringLiteral("保存更改?");
    c.title = QStringLiteral("退出");
    c.type = DialogType::Question;
    c.primaryButton = QStringLiteral("保存");
    c.cancelButton = QStringLiteral("放弃");
    c.checkbox.label = QStringLiteral("不再询问");
    c.checkbox.checked = true;
    c.hasCheckbox = true;
    IConfirmationResult cr = dlg.confirm(c);
    CHECK(!cr.confirmed);       // headless 默认
    CHECK(cr.hasCheckbox);      // checkbox 定义被带回
    CHECK(!cr.checkboxChecked); // headless 默认未勾选兑现

    // hasDialog / onWillShowDialog / onDidShowDialog（Event<void> → 回调+撤销句柄）。
    int willCount = 0, didCount = 0;
    auto willSub = dlg.onWillShowDialog([&]() { ++willCount; });
    auto didSub = dlg.onDidShowDialog([&]() { ++didCount; });
    CHECK(willSub != nullptr && didSub != nullptr);
    CHECK(!dlg.hasDialog()); // show 后同步兑现，队列空
    dlg.confirm(c);
    CHECK(willCount == 1);
    CHECK(didCount == 1);
    willSub->dispose();
    didSub->dispose();
    dlg.confirm(c);
    CHECK(willCount == 1); // 退订后不再触发
    CHECK(didCount == 1);

    // prompt / input / about 全链路（headless 安全默认不崩）。
    IPrompt p;
    p.message = QStringLiteral("选择");
    IPromptButton b;
    b.label = QStringLiteral("确定");
    b.run = [](const ICheckboxResult &) { return 0; };
    p.buttons.append(b);
    CHECK(dlg.prompt(p).result == -1); // headless：无按钮被按
    IInput in;
    in.message = QStringLiteral("输入名字");
    IInputElement el;
    el.value = QStringLiteral("默认");
    in.inputs.append(el);
    CHECK(dlg.input(in).values.isEmpty()); // headless：无输入
    dlg.about();

    // UI handler 结果注入：订阅 willShow 时同步把结果写回 model item.close()。
    {
        DialogService injected;
        auto sub = injected.onWillShowDialog([&]() {
            if (injected.model().dialogs().isEmpty())
                return;
            auto item = injected.model().dialogs().first();
            IDialogResult r;
            r.kind = IDialogResult::Kind::Confirmation;
            r.confirmation.confirmed = true;
            r.confirmation.hasCheckbox = item.args.confirmation.hasCheckbox;
            r.confirmation.checkboxChecked = true;
            item.close(r);
        });
        IConfirmation c2;
        c2.message = QStringLiteral("注入确认");
        c2.hasCheckbox = true;
        auto r2 = injected.confirm(c2);
        CHECK(r2.confirmed);          // UI 注入的结果生效
        CHECK(r2.checkboxChecked);    // checkbox 回传
        CHECK(!injected.hasDialog()); // close 后出队
    }

    CHECK(ServiceTypeTag<IDialogService>::value() == "dialogService");
    // Severity.fromValue（severity.ts:26）：解析 error/warning/warn/info，其余 Ignore。
    using nextpilot::plotscope::foundation::Severity;
    using nextpilot::plotscope::foundation::severityFromValue;
    CHECK(severityFromValue(QStringLiteral("error")) == Severity::Error);
    CHECK(severityFromValue(QStringLiteral("WARNING")) == Severity::Warning);
    CHECK(severityFromValue(QStringLiteral("warn")) == Severity::Warning);
    CHECK(severityFromValue(QStringLiteral("info")) == Severity::Info);
    CHECK(severityFromValue(QStringLiteral("unknown")) == Severity::Ignore);
}

static void testLogService()
{
    using namespace nextpilot::plotscope::log;
    using nextpilot::plotscope::log::LogService;

    // 级别名对位基准 LogLevel 规范名（log.ts:14）。
    CHECK(levelName(LogLevel::Off) == QStringLiteral("off"));
    CHECK(levelName(LogLevel::Trace) == QStringLiteral("trace"));
    CHECK(levelName(LogLevel::Warning) == QStringLiteral("warn"));
    CHECK(levelFromName(QStringLiteral("warning")) == LogLevel::Warning);
    CHECK(levelFromName(QStringLiteral("DEBUG")) == LogLevel::Debug);

    LogService svc;
    CHECK(svc.getLevel() == LogLevel::Info); // 对位 DEFAULT_LOG_LEVEL（log.ts:41）

    // canLog 语义（log.ts:60）：Off 关闭；阈值 <= 消息级别才记录。
    CHECK(!svc.canLog(LogLevel::Debug)); // Info 阈值过滤 debug
    CHECK(svc.canLog(LogLevel::Info));
    CHECK(svc.canLog(LogLevel::Error));
    svc.setLevel(LogLevel::Off);
    CHECK(!svc.canLog(LogLevel::Error));

    // 级别变更事件（对位基准 onDidChangeLogLevel）：变化才 fire，dispose 后退订。
    int fired = 0;
    LogLevel lastFired = LogLevel::Info;
    auto handle = svc.onDidChangeLogLevel()([&](LogLevel level) {
        ++fired;
        lastFired = level;
    });
    svc.setLevel(LogLevel::Off); // 已是 Off，不 fire
    CHECK(fired == 0);
    svc.setLevel(LogLevel::Debug);
    CHECK(fired == 1);
    CHECK(lastFired == LogLevel::Debug);
    handle->dispose();
    svc.setLevel(LogLevel::Info);
    CHECK(fired == 1); // 退订后不再 fire

    // 门面方法写进同一条消息流；级别过滤生效。
    svc.setLevel(LogLevel::Info);
    svc.info(QStringLiteral("i1"), QStringLiteral("test"));
    svc.warn(QStringLiteral("w1"), QStringLiteral("test"));
    svc.error(QStringLiteral("e1"), QStringLiteral("test"));
    svc.debug(QStringLiteral("d1"), QStringLiteral("test")); // 被 Info 阈值过滤
    CHECK(svc.size() == 3);
    const auto all = svc.filtered({});
    CHECK(all.at(0).level == QStringLiteral("info"));
    CHECK(all.at(1).level == QStringLiteral("warn"));
    CHECK(all.at(2).level == QStringLiteral("error"));
    svc.flush(); // 对位 logService.ts:55：转发给底层 logger，不崩即可

    // flush() 必须真正落盘（对位基准 fileLog.ts flush）。注入指向临时文件的
    // FileLogger，append 后未 flush 时文件为空，flush 后内容含刚写的一条。
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const QString logPath = QDir(tmp.path()).filePath(QStringLiteral("nested/plotscope.log"));
    auto fileLogger = std::make_shared<FileLogger>(logPath);
    svc.setLogger(fileLogger);
    svc.info(QStringLiteral("flushed-message"), QStringLiteral("a9"));
    svc.flush();
    QFile f(logPath);
    CHECK(f.exists());
    CHECK(f.open(QIODevice::ReadOnly | QIODevice::Text));
    const QByteArray content = f.readAll();
    f.close();
    CHECK(content.contains("flushed-message"));
    CHECK(content.contains("[a9]"));
    CHECK(fileLogger->bufferedCount() == 0); // flush 后缓冲清空

    // 恢复为 NullLogger，避免后续用例把这条测试消息写到默认路径。
    svc.setLogger(std::make_shared<NullLogger>());
}

static void testTelemetry()
{
    using namespace nextpilot::plotscope::telemetry;
    NullTelemetryServiceShape tm;
    // noop 契约：level 恒 Off，publicLog 无副作用（不崩即可）；注入属性不应改变级别。
    CHECK(tm.telemetryLevel() == TelemetryLevel::Off);
    tm.publicLog("a", {{"k", "v"}}, {{"ms", 1.5}});
    tm.publicLog("b");
    CHECK(tm.telemetryLevel() == TelemetryLevel::Off);
    CHECK(ServiceTypeTag<ITelemetryService>::value() == "telemetryService");
}

static void testAccessorIntegration()
{
    using namespace nextpilot::plotscope;
    workspace::WorkspaceService ws;
    environment::EnvironmentService env(environment::EnvironmentService::Options{});
    notification::NotificationService ns;
    dialogs::DialogService dlg;
    telemetry::NullTelemetryServiceShape tm;

    ServiceIdentifier<workspace::IWorkspaceContextService> kWorkspace{"contextService"};
    ServiceIdentifier<environment::IEnvironmentService> kEnvironment{"environmentService"};
    ServiceIdentifier<notification::INotificationService> kNotification{"notificationService"};
    ServiceIdentifier<dialogs::IDialogService> kDialogs{"dialogService"};
    ServiceIdentifier<telemetry::ITelemetryService> kTelemetry{"telemetryService"};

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

TEST_CASE("test platform services")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QCoreApplication app(_argc, _argv);
    testWorkspace();
    testEnvironment();
    testNotification();
    testDialogs();
    testLogService();
    testTelemetry();
    testAccessorIntegration();
    std::printf("[platform-services] all checks passed\n");
}
