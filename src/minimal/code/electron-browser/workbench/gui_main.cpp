// plotscope-minimal —— 最小工作台（一个没有插件的 VSCode 空壳）（契约 §19/§20：第二产品可复用的硬证据）。
// 本文件是**产品入口**，对位 VSCode `src/vs/code/electron-main/main.ts`：只做产品身份、命令行、settings
// 落盘目录、事件循环与冒烟判据。产品无关的启动编排归组合根 `WorkbenchStarter`（对位 `workbench.desktop.main.ts`），
// 扩展诊断归 `ExtensionManagementCLI`（对位 `extensionManagementCLI.ts`）——换产品只换这份入口；工作台代码与完整
// 产品共用同一份 ps_workbench_browser（不链接、不注册任何 ps_contrib_* 业务包），零产品分支。
#include "Workbench.h"
#include "WorkbenchStarter.h"
#include "ProductConfiguration.h"
#include "workbench/common/views/ViewRegistry.h"
#include "workbench/contrib/files/browser/FileExplorerContribution.h"
#include "workbench/services/extensions/browser/ExtensionManagementCLI.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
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
            if (msg.contains(QStringLiteral("does not support propagateSizeHints")))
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
    QApplication app(argc, argv);

    nextpilot::plotscope::product::ProductConfiguration spec;
    spec.id = QStringLiteral("minimal");
    spec.displayName = QStringLiteral("PlotScope Minimal");
    spec.version = QStringLiteral("0.1.0");
    spec.defaultPanels = {{nextpilot::plotscope::workbench::files::fileExplorerViewId(), QString(), true}};
    QApplication::setApplicationName(spec.id);
    QApplication::setApplicationVersion(spec.version);

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("%1（空工作台独立产物：零模块 / 零工具箱 / 零解析器）").arg(spec.displayName));
    const QCommandLineOption smokeOpt(
        QStringLiteral("smoke"), QStringLiteral("建窗、跑一轮事件循环后退出；出现 warning/critical/fatal 即非零退出"));
    const QCommandLineOption contribOpt(QStringLiteral("contributions"),
                                        QStringLiteral("打印 views/customEditors 声明与 owner（业务 owner 必须为 0）"));
    // 外部扩展目录为权威来源，优先于 PS_EXTENSIONS_DIR 环境变量。
    const QCommandLineOption extDirOpt(QStringLiteral("extensions-dir"), QStringLiteral("扫描并登记外部扩展目录"),
                                       QStringLiteral("dir"));
    const QCommandLineOption listExtOpt(QStringLiteral("list-extensions"),
                                        QStringLiteral("扫描 --extensions-dir 并打印扫描/校验/加载结果后退出"));
    parser.addOption(smokeOpt);
    parser.addOption(contribOpt);
    parser.addOption(extDirOpt);
    parser.addOption(listExtOpt);
    // 既有的 --help / --version 缺口：注册后由 QCommandLineParser 统一输出（含用法与全部选项）。
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("folder"), QStringLiteral("工作区文件夹；缺省当前目录"),
                                 QStringLiteral("[folder]"));
    parser.process(app);

    const QString extRoot =
        parser.isSet(extDirOpt) ? QDir::cleanPath(parser.value(extDirOpt)) : qEnvironmentVariable("PS_EXTENSIONS_DIR");
    if (parser.isSet(listExtOpt))
    {
        if (extRoot.isEmpty())
        {
            std::fprintf(stderr, "--list-extensions 需要 --extensions-dir 或 PS_EXTENSIONS_DIR\n");
            return 2;
        }
        return nextpilot::plotscope::workbench::ExtensionManagementCLI::ls(extRoot);
    }

    const QStringList folders = parser.positionalArguments();
    spec.workspaceFolder = folders.isEmpty() ? QDir::currentPath() : QFileInfo(folders.first()).absoluteFilePath();

    const bool smoke = parser.isSet(smokeOpt);
    if (smoke)
        qInstallMessageHandler(smokeMessageHandler);

    // settings 落盘到 AppConfigLocation（目录名来自产品身份，故留在入口）；损坏文件由配置服务安全回退。
    const QString settingsDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    if (!settingsDir.isEmpty())
        QDir().mkpath(settingsDir);
    const QString settingsPath = settingsDir.isEmpty() ? QString() : settingsDir + QStringLiteral("/settings.json");

    // 入口只给产品身份、settings 路径、扩展根；不建服务容器、不认识具体 contrib。
    nextpilot::plotscope::workbench::WorkbenchStarter starter(spec, settingsPath, extRoot);
    starter.startup(); // 扩展服务的 initialize 由 startup 接手，入口不再自己扫扩展
    auto *window = starter.workbench();

    if (parser.isSet(contribOpt))
    {
        // core 命名空间是内置保留区（外部扩展已被拒绝），app.skeleton 是壳布局 owner；不逐 feature 维护白名单。
        auto isShellOwner = [](const QString &owner) {
            return owner == QStringLiteral("app.skeleton") || owner.startsWith(QStringLiteral("core."));
        };
        auto *views = starter.viewRegistry();
        int count = 0;
        int businessOwners = 0;
        if (views)
        {
            for (const QString &owner : views->declaredOwners())
            {
                if (!isShellOwner(owner))
                    ++businessOwners;
                for (const auto &c : views->containersOf(owner))
                    for (const auto &v : views->viewsIn(c.id))
                    {
                        std::printf("views %s owner=%s container=%s area=%s\n", qPrintable(v.id), qPrintable(owner),
                                    qPrintable(c.id), qPrintable(c.area));
                        ++count;
                    }
                for (const auto &ce : views->customEditorsOf(owner))
                {
                    std::printf("customEditors %s owner=%s priority=%d\n", qPrintable(ce.viewType), qPrintable(owner),
                                ce.priority);
                    ++count;
                }
            }
        }
        std::printf("contributions: %d businessOwners: %d\n", count, businessOwners);
        return businessOwners == 0 ? 0 : 2;
    }

    window->show();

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
        // 验收 18/20：空工作台冒烟必须干净——无 qFatal、无 Qt 警告、退出码 0。
        if (rc != 0 || g_criticals > 0 || g_warnings > 0)
            return 2;
    }
    return rc;
}
