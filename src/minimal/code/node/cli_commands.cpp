#include "cli_commands.h"

#include "cli_process_main.h"

#include <QCoreApplication>
#include <QTextStream>

namespace nextpilot::plotscope::code::cli {

void registerCliCommands(CliProcessMain &process)
{
    process.addCommand({QStringLiteral("--version"), {}, QStringLiteral("打印产品版本"), {}, [](const QStringList &) {
                            QTextStream out(stdout);
                            out << QCoreApplication::applicationName() << ' ' << QCoreApplication::applicationVersion()
                                << '\n';
                            return 0;
                        }});

    // 命令清单由注册表动态生成，新增命令后自动出现在这里，不需要改入口。
    process.addCommand(
        {QStringLiteral("--commands"), {}, QStringLiteral("列出已注册命令"), {}, [&process](const QStringList &) {
             QTextStream out(stdout);
             process.printCommands(out);
             return 0;
         }});
}

} // namespace nextpilot::plotscope::code::cli
