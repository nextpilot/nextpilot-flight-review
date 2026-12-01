#pragma once

// CLI 参数解析：对位 VSCode `NativeParsedArgs` / `parseCLIProcessArgv`。
// 选项声明集中在这里，`cli_main.cpp` 只消费解析结果，不维护选项分支。

#include <QString>
#include <QStringList>
#include <QTextStream>

namespace nextpilot::plotscope::code::cli {

struct CliArgs
{
    bool help = false;
    bool version = false;
    bool listExtensions = false;
    bool showVersions = false;
    bool status = false;
    bool verbose = false;
    QString extensionsDir;
    QString error;
};

CliArgs parseCliArgs(const QStringList &arguments);
void printCliHelp(QTextStream &out);
void printCliVersion(QTextStream &out);

} // namespace nextpilot::plotscope::code::cli
