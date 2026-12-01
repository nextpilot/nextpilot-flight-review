#include "cli_process_main.h"

#include <cstdio>
#include <utility>

namespace nextpilot::plotscope::code::cli {

void CliProcessMain::addCommand(CliCommand command) { m_commands.push_back(std::move(command)); }

const CliCommand *CliProcessMain::findCommand(const QString &name) const
{
    for (const CliCommand &command : m_commands)
    {
        if (command.name == name)
            return &command;
        for (const QString &alias : command.aliases)
            if (alias == name)
                return &command;
    }
    return nullptr;
}

void CliProcessMain::printUsage(QTextStream &out) const
{
    out << "用法: plotscope-minimal-cli <命令> [参数]\n\n";
    out << "命令:\n";
    printCommands(out);
    out << "\n使用 --help 查看本帮助，--commands 列出已注册命令。\n";
}

void CliProcessMain::printCommands(QTextStream &out) const
{
    for (const CliCommand &command : m_commands)
    {
        out << "  " << command.name;
        if (!command.aliases.isEmpty())
            out << " (" << command.aliases.join(QStringLiteral(", ")) << ')';
        if (!command.summary.isEmpty())
            out << "\t" << command.summary;
        out << '\n';
    }
}

int CliProcessMain::run(const QStringList &arguments)
{
    if (arguments.size() < 2)
    {
        QTextStream out(stdout);
        printUsage(out);
        return 1;
    }

    const QString commandName = arguments.at(1);
    if (commandName == QStringLiteral("--help") || commandName == QStringLiteral("-h"))
    {
        QTextStream out(stdout);
        printUsage(out);
        return 0;
    }

    const CliCommand *command = findCommand(commandName);
    if (!command)
    {
        std::fprintf(stderr, "未知命令: %s\n", qPrintable(commandName));
        QTextStream out(stderr);
        printUsage(out);
        return 2;
    }

    return command->handler(arguments.mid(2));
}

} // namespace nextpilot::plotscope::code::cli
