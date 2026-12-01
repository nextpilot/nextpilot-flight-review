// plotscope-minimal-cli —— minimal headless 入口。
// 对位 VSCode `src/vs/code/node/cli.ts`：入口解析参数并处理 --help/--version，
// 其余进程内命令交给 CliProcessMain（对位 cliProcessMain.ts 的 CliMain）。

#include "CliArgs.h"
#include "CliProcessMain.h"

#include <QCoreApplication>
#include <QTextStream>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("plotscope-minimal-cli"));
    QCoreApplication::setApplicationVersion(QStringLiteral(PS_VERSION));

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

    nextpilot::plotscope::code::cli::CliProcessMain process;
    return process.run(args);
}
