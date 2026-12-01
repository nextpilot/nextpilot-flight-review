#include "CliArgs.h"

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
        else if (arg == QStringLiteral("--show-versions"))
            args.showVersions = true;
        else if (arg == QStringLiteral("--status"))
            args.status = true;
        else if (arg == QStringLiteral("--verbose"))
            args.verbose = true;
        else if (arg == QStringLiteral("--extensions-dir"))
        {
            if (i + 1 >= arguments.size())
            {
                args.error = QStringLiteral("--extensions-dir 缺少目录参数");
                return args;
            }
            args.extensionsDir = arguments.at(++i);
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
    out << "用法: plotscope-minimal-cli [选项]\n\n"
        << "选项:\n"
        << "  -h, --help                 显示本帮助\n"
        << "  -v, --version              显示版本\n"
        << "  --list-extensions          列出扩展（别名 --extensions）\n"
        << "  --show-versions            与 --list-extensions 同用时显示版本\n"
        << "  --extensions-dir <dir>     指定扩展目录\n"
        << "  --status                   输出 minimal CLI 状态\n"
        << "  --verbose                  输出详细日志\n";
}

void printCliVersion(QTextStream &out)
{
    out << QCoreApplication::applicationName() << ' ' << QCoreApplication::applicationVersion() << '\n';
}

} // namespace nextpilot::plotscope::code::cli
