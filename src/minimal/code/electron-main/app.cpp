#include "app.h"

#include "windowsConsole.h"

#include "code/electron-browser/workbench/workbench.h" // bootstrap（对位 workbench.ts）
#include "workbench/browser/workbench.h"               // 工作台本体（showWindow 等需要完整类型）

#include "platform/commands/common/commands.h"
#include "platform/extensionManagement/common/extensionManagementCLI.h"
#include "platform/extensionManagement/node/extensionManagementService.h"
#include "code/node/cliProcessMain.h"
#include "workbench/services/driver/browser/driver.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPixmap>
#include <QScreen>
#include <QStandardPaths>
#include <QTextStream>
#include <QTimer>

#include <cstdio>
#include <cstdlib>
#include <vector>

namespace nextpilot::plotscope::code::workbench {

// 别名：本文件在 code::workbench 里，直接写 workbench:: 会先查 code::workbench 自身，
// 容易误读成本命名空间；对位物（工作台本体 / 命令注册表）显式走别名。
namespace pswb = ::nextpilot::plotscope::workbench;
namespace pscommands = ::nextpilot::plotscope::commands;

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

CodeApplication::CodeApplication(product::IProductConfiguration spec, const cli::CliArgs &args)
    : m_spec(std::move(spec)), m_args(args),
      m_extensionsRoot(m_args.extensionsDir.isEmpty() ? qEnvironmentVariable("PS_EXTENSIONS_DIR")
                                                      : QDir::cleanPath(m_args.extensionsDir))
{
}

// 纯 CLI 命令：命中即在建 Workbench 前 headless 执行（结构对位 VSCode 的
// shouldSpawnCliProcess 分支，但命令集不同——VSCode 的 --status 走 GUI/IPC，
// 本产品单进程无对应机制，故 --status/--contributions 都在此 headless 处理）。
int CodeApplication::runCliCommands() const
{
    const QString &extRoot = m_extensionsRoot;
    if (m_args.listExtensions)
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--list-extensions 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        return pswb::ExtensionManagementCLI::listExtensions(extRoot, m_args.showVersions, m_args.category);
    }
    // 对位 VSCode cliProcessMain.ts doRun：install/uninstall/update/locate 四条命令。
    // 落在本入口（而非 headless CliMain）是载体差异：ExtensionManagementCLI 编在
    // ps_workbench_browser，headless CLI 不能链它（会污染 CLI 纯 Core），故 GUI 入口承载。
    if (!m_args.installExtension.isEmpty())
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--install-extension 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        pswb::ExtensionManagementService extService(extRoot);
        return pswb::ExtensionManagementCLI::installExtensions(extService, m_args.installExtension, m_args.force);
    }
    if (!m_args.uninstallExtension.isEmpty())
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--uninstall-extension 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        pswb::ExtensionManagementService extService(extRoot);
        return pswb::ExtensionManagementCLI::uninstallExtensions(extService, m_args.uninstallExtension, m_args.force);
    }
    if (m_args.updateExtensions)
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--update-extensions 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        // 基准 updateExtensions 从已安装扩展的 gallery 源升级；本仓以 extRoot 下同名 VSIX 为候选源。
        pswb::ExtensionManagementService extService(extRoot);
        return pswb::ExtensionManagementCLI::updateExtensions(extService, {extRoot});
    }
    if (!m_args.locateExtension.isEmpty())
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--locate-extension 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        pswb::ExtensionManagementService extService(extRoot);
        return pswb::ExtensionManagementCLI::locateExtension(extService, m_args.locateExtension);
    }
    if (m_args.contributions)
    {
        QTextStream out(stdout);
        return cli::printContributionDiagnostic(out);
    }
    if (m_args.status)
    {
        QTextStream out(stdout);
        cli::CliMain cli;
        return cli.run(m_args);
    }
    if (!m_args.contributedFlag.isEmpty())
    {
        // 贡献命令（本地扩展）：与 --status 同一路径，起窗口前 headless 执行。
        cli::CliMain cli;
        return cli.run(m_args);
    }
    return -1; // 不是纯 CLI 调用：继续起窗
}

int CodeApplication::runWorkbench()
{
    m_spec.workspaceFolder =
        m_args.folders.isEmpty() ? QDir::currentPath() : QFileInfo(m_args.folders.first()).absoluteFilePath();

    const bool smoke = m_args.smoke;
    if (smoke)
        qInstallMessageHandler(smokeMessageHandler);

    // settings 落盘到 AppConfigLocation（目录名来自产品身份，故留在入口）；损坏文件由配置服务安全回退。
    const QString settingsDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (!settingsDir.isEmpty())
        QDir().mkpath(settingsDir);
    const QString settingsPath = settingsDir.isEmpty() ? QString() : settingsDir + QStringLiteral("/settings.json");

    // 入口只给产品身份、settings 路径、扩展根；不建服务容器、不认识具体 contrib。
    // 组装（建容器 → 建工作台 → startup）归 bootstrap，对位 `code/electron-browser/workbench/workbench.ts`。
    std::unique_ptr<pswb::Workbench> workbench = createWorkbench(m_spec, settingsPath, m_extensionsRoot);
    if (!workbench)
    {
        std::fprintf(stderr, "工作台装配失败：服务容器不可用\n");
        return 2;
    }

    // --mcp：startup 后所有业务命令已注册进全局 commandsRegistry，经 mcp.startStdio
    // 进入 stdio 循环，不起窗口、不跑 GUI 事件循环。入口只认 command id，不认识 MCP 实现；
    // 零业务壳未链 mcp contribution 时命令不存在，按未知命令优雅报错而非链接失败。
    if (m_args.mcp)
    {
        QString mcpError;
        const QVariant rc = pscommands::commandsRegistry().executeById(QStringLiteral("mcp.startStdio"), {}, &mcpError);
        if (!rc.isValid())
        {
            std::fprintf(stderr, "--mcp 不可用：当前产物未链接 MCP contribution（%s）\n",
                         mcpError.toUtf8().constData());
            return 2;
        }
        return rc.toInt();
    }

    auto *window = workbench.get();

    // 首次启动最大化、有几何快照沿用上次：判断与显示都归组合根宿主，入口只转发一句。
    window->showWindow();

    // --shot：起窗（可选先执行 --shot-command）→ 全屏截图落盘 → 退出。基准没有对应
    // 参数（基准截图走 smoketest driver 的 capturePage，见 ui-driver），这是本地实用
    // 工具：CI workbench 分支与日常截图验证一条命令出图。
    if (!m_args.shot.isEmpty())
    {
        const cli::CliArgs &args = m_args;
        QTimer::singleShot(1800, window, [window, &args]() {
            if (!args.shotCommand.isEmpty())
            {
                QString err;
                const QVariant rc = pscommands::commandsRegistry().executeById(args.shotCommand, {}, &err);
                if (!rc.isValid())
                    std::fprintf(stderr, "--shot-command %s 失败：%s\n", args.shotCommand.toUtf8().constData(),
                                 err.toUtf8().constData());
            }
            QTimer::singleShot(600, window, [&args]() {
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
    if (m_args.enableSmokeTestDriver)
    {
        if (m_args.driverScript.isEmpty())
        {
            std::fprintf(stderr, "--enable-smoke-test-driver 需要 --driver-script <json>\n");
            return 2;
        }
        QFile scriptFile(m_args.driverScript);
        if (!scriptFile.open(QIODevice::ReadOnly))
        {
            std::fprintf(stderr, "无法打开驱动脚本：%s\n", m_args.driverScript.toUtf8().constData());
            return 2;
        }
        const QJsonArray steps =
            QJsonDocument::fromJson(scriptFile.readAll()).object().value(QStringLiteral("steps")).toArray();
        std::vector<pswb::DriverStep> driverSteps;
        for (const auto &v : steps)
        {
            const QJsonObject o = v.toObject();
            pswb::DriverStep step;
            step.op = o.value(QStringLiteral("op")).toString();
            step.params = o.value(QStringLiteral("params")).toObject().toVariantMap();
            driverSteps.push_back(step);
        }
        const QString outDir = m_args.driverOutDir.isEmpty() ? QStringLiteral("driver-out") : m_args.driverOutDir;
        QDir().mkpath(outDir);
        auto *driver = new pswb::BrowserWindowDriver(window);
        driver->runScript(driverSteps, outDir, [](int code) { QCoreApplication::exit(code); });
    }

    if (smoke)
    {
        // 一轮事件循环：让 dock、ribbon、面板工厂补登、首帧布局跑完，再退出。
        QTimer::singleShot(0, window, []() {
            QCoreApplication::processEvents();
            QCoreApplication::quit();
        });
    }

    const int rc = QApplication::exec();
    if (smoke)
    {
        std::fprintf(stderr, "[minimal-smoke] warnings=%d criticals=%d rc=%d\n", g_warnings, g_criticals, rc);
        // 空工作台冒烟必须干净——无 qFatal、无 Qt 警告、退出码 0。
        if (rc != 0 || g_criticals > 0 || g_warnings > 0)
            return 2;
    }
    return rc;
}

int CodeApplication::run()
{
    const int cliRc = runCliCommands();
    if (cliRc >= 0)
        return cliRc;
    return runWorkbench();
}

} // namespace nextpilot::plotscope::code::workbench
