// plotscope-minimal —— 最小工作台（一个没有插件的 VSCode 空壳）（契约 §19/§20：第二产品可复用的硬证据）。
// 本文件是**进程入口**，对位 VSCode `src/vs/code/electron-main/main.ts`：只做控制台路由、
// QApplication/资源初始化、产品身份、命令行解析与 `--help`/`--version` 这类早期分诊，
// 然后把控制权交给 `CodeApplication`（对位 `app.ts`）。
// 产品无关的启动编排归组合根 `Workbench::startup()`（对位 `vs/workbench/browser/workbench.ts`
// 的 startup），扩展诊断归 `ExtensionManagementCLI`——换产品只换这份入口；工作台代码与完整
// 产品共用同一份 ps_workbench_browser（不链接、不注册任何 ps_contrib_* 业务包），零产品分支。
#include "app.h"
#include "windowsConsole.h"

#include "product.h"
#include "workbench/contrib/files/browser/explorerFileContrib.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
#include <QTextStream>

#include <cstdio>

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

    nextpilot::plotscope::code::workbench::CodeApplication application(spec, args);
    return application.run();
}
