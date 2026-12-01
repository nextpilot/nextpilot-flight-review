// plotscope-minimal-cli —— minimal headless 入口。
// 对位 VSCode `src/vs/code/node/cli.ts`：入口只创建 QCoreApplication、注册命令，
// 再把 argv 交给 CliProcessMain；具体命令由 cli_commands / 后续贡献登记。

#include "cli_process_main.h"
#include "cli_commands.h"

#include <QCoreApplication>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("plotscope-minimal-cli"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));

    nextpilot::plotscope::code::cli::CliProcessMain process;
    nextpilot::plotscope::code::cli::registerCliCommands(process);
    return process.run(QCoreApplication::arguments());
}
