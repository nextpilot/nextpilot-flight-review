#pragma once

// CLI 参数解析的产品适配层：基准能力（OPTIONS 全表 / parseArgs / help / version）
// 已逐字对位到 `platform/environment/{common,node}/argv.*`；这里保留本产品特有的
// 本地命令（--contributions / --smoke / --mcp / 贡献命令 --flag），这些在 VSCode
// 基准中无对应物，不能塞进逐字对齐的 argv 表（否则污染 OPTIONS 键集合比对）。
//
// 因此本层职责：把 QCoreApplication::arguments() 交给 argv::parseCLIProcessArgv，
// 再把 NativeParsedArgs 回填到 CliArgs（产品本地扩展字段单独解析）。GUI 与 CLI
// 两个入口共用这份适配层，命令集天然一致。

#include "platform/environment/common/argv.h"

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
    // 对位基准 argv 'enable-smoke-test-driver'（argv.ts:184）：起窗后挂工作台驱动执行脚本。
    bool enableSmokeTestDriver = false;
    // --driver-script <json>：驱动步骤脚本（与 --enable-smoke-test-driver 配套）。
    QString driverScript;
    // --driver-out-dir <dir>：capturePage 落盘目录（缺省 ./driver-out）。
    QString driverOutDir;
    QString extensionsDir;
    QStringList folders;         // 位置参数：工作区文件夹（缺省当前目录）
    QString contributedFlag;     // 命中贡献命令时记录的 --flag（见 workbench/common/cliCommands.h）
    QStringList contributedArgs; // 贡献命令 --flag 之后、下一个 --option 之前的位置参数

    // 基准 cliProcessMain.ts doRun 分发的扩展管理命令（对位 argv.ts OPTIONS 键名）
    QStringList installExtension;   // --install-extension / --install-builtin-extension
    QStringList uninstallExtension; // --uninstall-extension
    QStringList locateExtension;    // --locate-extension
    bool updateExtensions = false;  // --update-extensions
    bool showVersions = false;      // --show-versions
    QString category;               // --category
    bool force = false;             // --force
    bool preRelease = false;        // --pre-release
    bool addMcp = false;            // --add-mcp（定义落库，由 mcp contribution 承载）
    bool fileWrite = false;         // --file-write（argsFile 路径在 folders[0]）
    bool fileChmod = false;         // --file-chmod
    // 以下两字段仅供 shouldSpawnCliProcess 判据使用（对位 cli.ts:34,41）。
    QString installSource;        // --install-source
    bool telemetry = false;       // --telemetry
    bool spawnCliProcess = false; // shouldSpawnCliProcess(native) 的结果，供入口统一判据

    QString error;
};

CliArgs parseCliArgs(const QStringList &arguments);

// 对位 VSCode cli.ts:33-42 shouldSpawnCliProcess(argv: NativeParsedArgs): boolean。
// 基准用该判据决定是否把扩展管理/遥测命令转发给 CLI 进程；本仓单进程无 spawn 语义，
// 判据逐字对位同一字段集合，供 CLI/GUI 入口识别这类命令（函数同名、语义如实标注）。
bool shouldSpawnCliProcess(const environment::NativeParsedArgs &args);

void printCliHelp(QTextStream &out);
void printCliVersion(QTextStream &out);

} // namespace nextpilot::plotscope::code::cli
