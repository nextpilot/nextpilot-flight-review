#include "cliArgs.h"
#include "workbench/common/cliCommands.h"

#include <QCoreApplication>

namespace nextpilot::plotscope::code::cli {

CliArgs parseCliArgs(const QStringList &arguments)
{
    CliArgs args;
    for (int i = 1; i < arguments.size(); ++i)
    {
        const QString &arg = arguments.at(i);
        if (arg == QStringLiteral("-h") || arg == QStringLiteral("--help"))
            args.help = true;
        else if (arg == QStringLiteral("-v") || arg == QStringLiteral("--version"))
            args.version = true;
        else if (arg == QStringLiteral("--list-extensions") || arg == QStringLiteral("--extensions"))
            args.listExtensions = true;
        else if (arg == QStringLiteral("-s") || arg == QStringLiteral("--status"))
            args.status = true;
        else if (arg == QStringLiteral("--contributions"))
            args.contributions = true;
        else if (arg == QStringLiteral("--smoke"))
            args.smoke = true;
        else if (arg == QStringLiteral("--shot"))
        {
            // 截图模式的落盘路径必填：无值时提前报错，避免静默不产出图。
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--shot 缺少落盘路径参数");
                return args;
            }
            args.shot = arguments.at(++i);
        }
        else if (arg == QStringLiteral("--shot-command"))
        {
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--shot-command 缺少命令 id 参数");
                return args;
            }
            args.shotCommand = arguments.at(++i);
        }
        else if (arg == QStringLiteral("--enable-smoke-test-driver"))
            // 对位基准 NativeParsedArgs 'enable-smoke-test-driver'：起窗后挂工作台驱动。
            args.enableSmokeTestDriver = true;
        else if (arg == QStringLiteral("--driver-script"))
        {
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--driver-script 缺少脚本路径参数");
                return args;
            }
            args.driverScript = arguments.at(++i);
        }
        else if (arg == QStringLiteral("--driver-out-dir"))
        {
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--driver-out-dir 缺少目录参数");
                return args;
            }
            args.driverOutDir = arguments.at(++i);
        }
        else if (arg == QStringLiteral("--mcp"))
            args.mcp = true;
        else if (arg == QStringLiteral("--verbose"))
            args.verbose = true;
        else if (arg == QStringLiteral("--extensions-dir"))
        {
            if (i + 1 >= arguments.size() || arguments.at(i + 1).startsWith(QLatin1Char('-')))
            {
                args.error = QStringLiteral("--extensions-dir 缺少有效的目录参数");
                return args;
            }
            args.extensionsDir = arguments.at(++i);
        }
        else if (cliCommandsRegistry().find(arg))
        {
            // 贡献命令（本产品本地扩展）：记录 flag，收其后的位置参数直到下一个选项。
            args.contributedFlag = arg;
            while (i + 1 < arguments.size() && !arguments.at(i + 1).startsWith(QLatin1Char('-')))
                args.contributedArgs.append(arguments.at(++i));
        }
        else if (!arg.startsWith(QLatin1Char('-')))
        {
            // 位置参数（对位 VSCode NativeParsedArgs 的 `_`）：工作区文件夹，可多个。
            args.folders.append(arg);
        }
        else
        {
            args.error = QStringLiteral("未知选项: %1").arg(arg);
            return args;
        }
    }
    return args;
}

void printCliHelp(QTextStream &out)
{
    // 产品名取 applicationName：四个产物共用这一份 help，各自显示自己的身份。
    const QString executable = QCoreApplication::applicationName().isEmpty() ? QStringLiteral("plotscope")
                                                                             : QCoreApplication::applicationName();
    out << "用法: " << executable << " [选项] [folder]\n\n"
        << "纯 CLI 命令（命中即 headless 执行并退出，不建 GUI）:\n"
        << "  -h, --help                 显示本帮助\n"
        << "  -v, --version              显示版本\n"
        << "  --list-extensions          列出扩展（本地别名 --extensions）\n"
        << "  -s, --status               进程与环境诊断（Version/OS/Memory/Process，对位 VSCode --status）\n"
        << "  --contributions            输出进程级工作台贡献清单（id + phase，本地扩展）\n"
        << "  --verbose                  输出详细日志\n\n"
        << "GUI 选项:\n"
        << "  --extensions-dir <dir>     指定/扫描扩展目录\n"
        << "  --smoke                    建窗跑一轮事件循环后退出（warning/critical 即非零）\n"
        << "  --shot <path>              起窗后全屏截图落盘并退出（工作台截图验证）\n"
        << "  --shot-command <id>        --shot 截图前先执行的命令 id（缺省截初始态）\n"
        << "  --enable-smoke-test-driver 起窗后挂工作台驱动执行脚本（对位基准 smoketest driver）\n"
        << "  --driver-script <json>     驱动步骤脚本（与 --enable-smoke-test-driver 配套）\n"
        << "  --driver-out-dir <dir>     capturePage 落盘目录（缺省 ./driver-out）\n"
        << "  --mcp                      MCP server（stdio JSON-RPC，startup 后进入循环、不起窗）\n\n";

    // 贡献命令（随链接面增长：链了哪个 contrib 就多哪几条，本地扩展）。
    const QStringList contributed = cliCommandsRegistry().flags();
    if (!contributed.isEmpty())
    {
        out << "贡献命令（本地扩展，来自已链接的 contrib）:\n";
        for (const QString &flag : contributed)
        {
            const auto *cmd = cliCommandsRegistry().find(flag);
            out << "  " << flag;
            if (cmd && !cmd->description.isEmpty())
                out << "  " << cmd->description;
            out << '\n';
        }
        out << '\n';
    }

    out << "位置参数:\n"
        << "  folder                     工作区文件夹（缺省当前目录）\n";
}

void printCliVersion(QTextStream &out)
{
    out << QCoreApplication::applicationName() << ' ' << QCoreApplication::applicationVersion() << '\n';
}

} // namespace nextpilot::plotscope::code::cli
