#pragma once

// minimal CLI 的进程内调度器：对位 VSCode `src/vs/code/node/cliProcessMain.ts`。
// 入口只负责创建 QCoreApplication 和注册命令；具体命令由贡献文件登记，
// `cli_main.cpp` 不维护命令 switch。

#include <QString>
#include <QStringList>
#include <QTextStream>

#include <functional>
#include <vector>

namespace nextpilot::plotscope::code::cli {

struct CliCommand
{
    QString name;
    QStringList aliases;
    QString summary;
    QString usage;
    std::function<int(const QStringList &args)> handler;
};

class CliProcessMain
{
public:
    void addCommand(CliCommand command);

    // 返回进程退出码：0 成功/帮助，1 无命令，2 未知命令或参数错误。
    int run(const QStringList &arguments);

    void printUsage(QTextStream &out) const;
    void printCommands(QTextStream &out) const;

private:
    const CliCommand *findCommand(const QString &name) const;

    std::vector<CliCommand> m_commands;
};

} // namespace nextpilot::plotscope::code::cli
