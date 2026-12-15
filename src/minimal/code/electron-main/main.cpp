// plotscope-minimal —— 最小工作台（一个没有插件的 VSCode 空壳）（契约 §19/§20：第二产品可复用的硬证据）。
// 本文件是**产品入口**，对位 VSCode `src/vs/code/electron-main/main.ts`：只做产品身份、命令行、settings
// 落盘目录、事件循环与冒烟判据。产品无关的启动编排归组合根 `Workbench::startup()`（对位
// `vs/workbench/browser/workbench.ts` 的 startup），扩展诊断归 `ExtensionManagementCLI`
// （对位 `extensionManagementCLI.ts`）——换产品只换这份入口；工作台代码与完整产品共用同一份
// ps_workbench_browser（不链接、不注册任何 ps_contrib_* 业务包），零产品分支。
#include "workbench.h"
#include "product.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"
#include "platform/extensionManagement/common/extensionManagementCLI.h"
// --mcp：入口只经 headless command 能力面触发 stdio 循环，不 include 任何 contrib 头；
// 零业务壳（未链 mcp contribution）查不到该命令时优雅降级，仍能独立构建。
#include "platform/commands/common/commands.h"
// 对位基准 electron-main 收到 enable-smoke-test-driver 后挂 DriverService：驱动契约与
// Qt 实现见 workbench/services/driver/（common/driver.h 对位 common/driver.ts 的
// IWindowDriver；browser/driver 对位 browser/driver.ts 的 BrowserWindowDriver）。
#include "workbench/services/driver/browser/driver.h"
// 对位 VSCode cli.ts：GUI 与 CLI 消费同一份参数解析与进程诊断，不再各写一套命令行。
#include "code/node/cliArgs.h"
#include "code/node/cliProcessMain.h"
// GUI 子系统产物没有控制台：从终端启动时接回父控制台，--version/--help 才有输出。
#include "windowsConsole.h"
#include <QApplication>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScreen>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTimer>
#include <cstdio>
#include <cstdlib>
namespace {
int g_warnings = 0, g_criticals = 0;
// 冒烟期消息探针：保留 stderr 输出并计数供退出码判定（重点盯悬空 connect、空 QHash 迭代、空指针）。
void smokeMessageHandler(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    switch (type)
    {
        case QtWarningMsg:
            // 平台/字体库自身提示（非本产品代码）：如实打印但不计判据（否则无头/macOS 字体回退永不可能干净通过），
            // 保留 [plat]/[font] 两个 tag 以便 CI 日志区分被豁免的噪声来源。
            if (msg.contains(QStringLiteral("does not support propagateSizeHints")) ||
                msg.contains(QStringLiteral("XDG_RUNTIME_DIR not set")))
            {
                std::fprintf(stderr, "[minimal-smoke][plat] %s\n", msg.toUtf8().constData());
                break;
            }
            if (msg.contains(QStringLiteral("Populating font family aliases")) &&
                msg.contains(QStringLiteral("missing font family \"Sans Serif\"")))
            {
                std::fprintf(stderr, "[minimal-smoke][font] %s\n", msg.toUtf8().constData());
                break;
            }
            ++g_warnings;
            std::fprintf(stderr, "[minimal-smoke][warn] %s\n", msg.toUtf8().constData());
            break;
        case QtCriticalMsg:
            ++g_criticals;
            std::fprintf(stderr, "[minimal-smoke][crit] %s\n", msg.toUtf8().constData());
            break;
        case QtFatalMsg: std::fprintf(stderr, "[minimal-smoke][fatal] %s\n", msg.toUtf8().constData()); std::abort();
        default: std::fprintf(stderr, "[minimal-smoke] %s\n", msg.toUtf8().constData()); break;
    }
}

} // namespace

int main(int argc, char *argv[])
{
    // 必须在 QApplication 与任何 QTextStream(stdout) 之前：先决定这次启动是"终端里跑"
    // 还是"双击跑"，后面所有输出才落对地方。对位 Electron wWinMain 调
    // base::RouteStdioToConsole(false)；PS_NO_ATTACH_CONSOLE 对位 ELECTRON_NO_ATTACH_CONSOLE。
    if (!qEnvironmentVariableIsSet("PS_NO_ATTACH_CONSOLE"))
    {
        nextpilot::plotscope::code::workbench::routeStdioToConsole(false);
    }

    QApplication app(argc, argv);

    // SARibbonBar 以静态库形式链接，AUTORCC 生成的资源初始化符号不会被链接器自动保留：
    // 不显式初始化时 `:/SARibbon/image/resource/*` 全部缺失，图库的上/下/更多按钮图标为空、
    // 按钮画不出来（[W28b]）。资源必须在任何 QIcon 取值前就位，故紧跟 QApplication 初始化
    // （对位 VSCode 入口里的 Q_INIT_RESOURCE 用法）。
    Q_INIT_RESOURCE(SARibbonResource);

    nextpilot::plotscope::product::IProductConfiguration spec;
    // 应用身份取产品名，不再写死 minimal：`QStandardPaths::AppConfigLocation` 直接拿
    // applicationName 当目录名，写死 minimal 会让设置落到 %LOCALAPPDATA%\minimal（[W10]）。
    // 与 CLI 同一套口径：产品名由 CMake 的 PS_PRODUCT_NAME 注入（cli.cpp 已如此）。
#ifndef PS_PRODUCT_NAME
#define PS_PRODUCT_NAME "plotscope"
#endif
    spec.id = QString::fromLatin1(PS_PRODUCT_NAME);
    spec.displayName = QStringLiteral("PlotScope Minimal");
    spec.version = QStringLiteral("0.1.0");
    spec.defaultPanels = {{nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true}};
    QApplication::setApplicationName(spec.id);
    QApplication::setApplicationVersion(spec.version);

    // 唯一解析层（对位 VSCode parseCLIProcessArgv）：GUI 与 CLI 同一份 CliArgs。
    const auto args = nextpilot::plotscope::code::cli::parseCliArgs(QCoreApplication::arguments());
    if (!args.error.isEmpty())
    {
        QTextStream err(stderr);
        err << args.error << '\n';
        nextpilot::plotscope::code::cli::printCliHelp(err);
        return 2;
    }
    if (args.help)
    {
        QTextStream out(stdout);
        nextpilot::plotscope::code::cli::printCliHelp(out);
        return 0;
    }
    if (args.version)
    {
        QTextStream out(stdout);
        nextpilot::plotscope::code::cli::printCliVersion(out);
        return 0;
    }

    // 外部扩展目录为权威来源，优先于 PS_EXTENSIONS_DIR 环境变量。
    const QString extRoot =
        args.extensionsDir.isEmpty() ? qEnvironmentVariable("PS_EXTENSIONS_DIR") : QDir::cleanPath(args.extensionsDir);

    // 纯 CLI 命令：命中即在建 Workbench 前 headless 执行（结构对位 VSCode 的
    // shouldSpawnCliProcess 分支，但命令集不同——VSCode 的 --status 走 GUI/IPC，
    // 本产品单进程无对应机制，故 --status/--contributions 都在此 headless 处理）。
    if (args.listExtensions)
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--list-extensions 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        return nextpilot::plotscope::workbench::ExtensionManagementCLI::listExtensions(extRoot, args.showVersions,
                                                                                       args.category);
    }
    // 对位 VSCode cliProcessMain.ts doRun：install/uninstall/update/locate 四条命令。
    // 落在本入口（而非 headless CliMain）是载体差异：ExtensionManagementCLI 编在
    // ps_workbench_browser，headless CLI 不能链它（会污染 CLI 纯 Core），故 GUI 入口承载。
    if (!args.installExtension.isEmpty())
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--install-extension 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        return nextpilot::plotscope::workbench::ExtensionManagementCLI::installExtensions(
            extRoot, args.installExtension, args.force);
    }
    if (!args.uninstallExtension.isEmpty())
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--uninstall-extension 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        return nextpilot::plotscope::workbench::ExtensionManagementCLI::uninstallExtensions(
            extRoot, args.uninstallExtension, args.force);
    }
    if (args.updateExtensions)
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--update-extensions 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        // 基准 updateExtensions 从已安装扩展的 gallery 源升级；本仓以 extRoot 下同名 VSIX 为候选源。
        return nextpilot::plotscope::workbench::ExtensionManagementCLI::updateExtensions(extRoot, {extRoot});
    }
    if (!args.locateExtension.isEmpty())
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--locate-extension 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        return nextpilot::plotscope::workbench::ExtensionManagementCLI::locateExtension(extRoot, args.locateExtension);
    }
    if (args.contributions)
    {
        QTextStream out(stdout);
        return nextpilot::plotscope::code::cli::printContributionDiagnostic(out);
    }
    if (args.status)
    {
        QTextStream out(stdout);
        nextpilot::plotscope::code::cli::CliMain cli;
        return cli.run(args);
    }
    if (!args.contributedFlag.isEmpty())
    {
        // 贡献命令（本地扩展）：与 --status 同一路径，起窗口前 headless 执行。
        nextpilot::plotscope::code::cli::CliMain cli;
        return cli.run(args);
    }

    spec.workspaceFolder =
        args.folders.isEmpty() ? QDir::currentPath() : QFileInfo(args.folders.first()).absoluteFilePath();

    const bool smoke = args.smoke;
    if (smoke)
        qInstallMessageHandler(smokeMessageHandler);

    // settings 落盘到 AppConfigLocation（目录名来自产品身份，故留在入口）；损坏文件由配置服务安全回退。
    const QString settingsDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (!settingsDir.isEmpty())
        QDir().mkpath(settingsDir);
    const QString settingsPath = settingsDir.isEmpty() ? QString() : settingsDir + QStringLiteral("/settings.json");

    // 入口只给产品身份、settings 路径、扩展根；不建服务容器、不认识具体 contrib。
    // 4/4：直接建 Workbench（组合根宿主）并 startup()；入口不再认识旧组合根。
    nextpilot::plotscope::workbench::Workbench workbench(spec, settingsPath, extRoot);
    workbench.startup(); // 扩展服务的 initialize 由 startup 接手，入口不再自己扫扩展

    // --mcp：startup 后所有业务命令已注册进全局 commandsRegistry，经 mcp.startStdio
    // 进入 stdio 循环，不起窗口、不跑 GUI 事件循环。入口只认 command id，不认识 MCP 实现；
    // 零业务壳未链 mcp contribution 时命令不存在，按未知命令优雅报错而非链接失败。
    if (args.mcp)
    {
        QString mcpError;
        const QVariant rc = nextpilot::plotscope::commands::commandsRegistry().executeById(
            QStringLiteral("mcp.startStdio"), {}, &mcpError);
        if (!rc.isValid())
        {
            std::fprintf(stderr, "--mcp 不可用：当前产物未链接 MCP contribution（%s）\n",
                         mcpError.toUtf8().constData());
            return 2;
        }
        return rc.toInt();
    }

    auto *window = &workbench;

    // 首次启动最大化、有几何快照沿用上次：判断与显示都归组合根宿主，入口只转发一句。
    window->showWindow();

    // --shot：起窗（可选先执行 --shot-command）→ 全屏截图落盘 → 退出。基准没有对应
    // 参数（基准截图走 smoketest driver 的 capturePage，见 ui-driver），这是本地实用
    // 工具：CI workbench 分支与日常截图验证一条命令出图。
    if (!args.shot.isEmpty())
    {
        QTimer::singleShot(1800, window, [window, args]() {
            if (!args.shotCommand.isEmpty())
            {
                QString err;
                const QVariant rc =
                    nextpilot::plotscope::commands::commandsRegistry().executeById(args.shotCommand, {}, &err);
                if (!rc.isValid())
                    std::fprintf(stderr, "--shot-command %s 失败：%s\n", args.shotCommand.toUtf8().constData(),
                                 err.toUtf8().constData());
            }
            QTimer::singleShot(600, window, [args]() {
                const QPixmap pm = QGuiApplication::primaryScreen()->grabWindow(0);
                if (!pm.save(args.shot))
                    std::fprintf(stderr, "--shot 落盘失败：%s\n", args.shot.toUtf8().constData());
                QCoreApplication::exit(pm.isNull() ? 3 : 0);
            });
        });
    }

    // --enable-smoke-test-driver：起窗后把工作台交给驱动脚本（对位基准 app.ts 挂
    // DriverService；脚本词表见 BrowserWindowDriver::runScript 注释）。任一 op 失败不中断，
    // 全部步骤结束后按失败数定退出码（CI 可直接当冒烟断言用）。
    if (args.enableSmokeTestDriver)
    {
        if (args.driverScript.isEmpty())
        {
            std::fprintf(stderr, "--enable-smoke-test-driver 需要 --driver-script <json>\n");
            return 2;
        }
        QFile scriptFile(args.driverScript);
        if (!scriptFile.open(QIODevice::ReadOnly))
        {
            std::fprintf(stderr, "无法打开驱动脚本：%s\n", args.driverScript.toUtf8().constData());
            return 2;
        }
        const QJsonArray steps =
            QJsonDocument::fromJson(scriptFile.readAll()).object().value(QStringLiteral("steps")).toArray();
        std::vector<nextpilot::plotscope::workbench::DriverStep> driverSteps;
        for (const auto &v : steps)
        {
            const QJsonObject o = v.toObject();
            nextpilot::plotscope::workbench::DriverStep step;
            step.op = o.value(QStringLiteral("op")).toString();
            step.params = o.value(QStringLiteral("params")).toObject().toVariantMap();
            driverSteps.push_back(step);
        }
        const QString outDir = args.driverOutDir.isEmpty() ? QStringLiteral("driver-out") : args.driverOutDir;
        QDir().mkpath(outDir);
        auto *driver = new nextpilot::plotscope::workbench::BrowserWindowDriver(window);
        driver->runScript(driverSteps, outDir, [](int code) { QCoreApplication::exit(code); });
    }

    if (smoke)
    {
        // 一轮事件循环：让 dock、ribbon、面板工厂补登、首帧布局跑完，再退出。
        QTimer::singleShot(0, window, [&app]() {
            app.processEvents();
            app.quit();
        });
    }

    const int rc = app.exec();
    if (smoke)
    {
        std::fprintf(stderr, "[minimal-smoke] warnings=%d criticals=%d rc=%d\n", g_warnings, g_criticals, rc);
        // 空工作台冒烟必须干净——无 qFatal、无 Qt 警告、退出码 0。
        if (rc != 0 || g_criticals > 0 || g_warnings > 0)
            return 2;
    }
    return rc;
}
