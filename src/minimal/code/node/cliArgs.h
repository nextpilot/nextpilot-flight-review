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
    bool status = false;
    bool contributions = false;
    bool smoke = false; // GUI 专属：建窗、跑一轮事件循环后退出
    bool mcp = false;   // GUI 入口专属：startup 后进入 MCP stdio 循环（不起窗口）
    bool verbose = false;
    // --shot <path>：GUI 专属，起窗（可选执行 --shot-command）后全屏截图落盘并退出。
    QString shot;
    // --shot-command <id>：截图前执行的命令 id（缺省截初始态）。
    QString shotCommand;
    // 对位基准 argv 'enable-smoke-test-driver'（argv.ts:133）：起窗后挂工作台驱动执行脚本。
    bool enableSmokeTestDriver = false;
    // --driver-script <json>：驱动步骤脚本（与 --enable-smoke-test-driver 配套）。
    QString driverScript;
    // --driver-out-dir <dir>：capturePage 落盘目录（缺省 ./driver-out）。
    QString driverOutDir;
    QString extensionsDir;
    QStringList folders;         // 位置参数：工作区文件夹（缺省当前目录）
    QString contributedFlag;     // 命中贡献命令时记录的 --flag（见 workbench/common/cliCommands.h）
    QStringList contributedArgs; // 贡献命令 --flag 之后、下一个 --option 之前的位置参数
    QString error;
};

CliArgs parseCliArgs(const QStringList &arguments);
void printCliHelp(QTextStream &out);
void printCliVersion(QTextStream &out);

} // namespace nextpilot::plotscope::code::cli
