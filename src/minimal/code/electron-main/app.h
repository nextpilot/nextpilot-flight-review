#pragma once

// app.h —— 对位 VSCode `src/vs/code/electron-main/app.ts` 的 `CodeApplication`。
//
// 基准分工（1.148.0 实测路径）：
//   * `vs/code/electron-main/main.ts`：进程外壳——控制台路由、QApplication/Electron 初始化、
//     命令行解析、`--help`/`--version` 这类早期分诊，然后交给 `CodeApplication`。
//   * `vs/code/electron-main/app.ts`：应用本体——单实例与 IPC、CLI 子命令（扩展管理）分派、
//     创建窗口（`code/electron-browser/workbench/workbench.ts` 的 bootstrap 在这里被拉起）、
//     window-open 事件、smoke driver 挂载、退出码归并。
//
// 本仓落地口径：`main.cpp` 只留入口外壳（见该文件头注释），本类承接上列"应用本体"职责。
// 承载差异（如实记录）：
//   * 基准单实例靠 `app.requestSingleInstanceLock()` + IPC；本仓单进程无 IPC，故无单实例分支
//     （多开会各起一份，与现状一致，不是本类引入的退化）。
//   * 基准窗口有 1..n 个并由 `IWindowsMainService` 管；本仓一个 Workbench 就是一个窗口，
//     故窗口管理退化为"建 Workbench → show"。

#include "code/node/cliArgs.h"
#include "product.h"

#include <QString>

namespace nextpilot::plotscope::code::workbench {

// 对位 app.ts:CodeApplication。生命周期 = 一次进程启动；run() 返回进程退出码。
class CodeApplication
{
public:
    // spec 由产品入口给出（产品身份/默认面板），args 为已解析的命令行。
    CodeApplication(product::IProductConfiguration spec, const cli::CliArgs &args);

    // 对位 `CodeApplication.startup()`：跑完一次启动，返回退出码。
    int run();

private:
    // 纯 CLI 分支（扩展管理 / --status / --contributions / 贡献命令）。
    // 命中即返回退出码；一条都不命中返回 -1（未消费，继续走起窗路径）。
    int runCliCommands() const;

    // 起窗路径：建 Workbench → startup → （可选 --mcp / --shot / 驱动）→ exec。
    int runWorkbench();

    product::IProductConfiguration m_spec;
    const cli::CliArgs &m_args;
    QString m_extensionsRoot; // 外部扩展目录（--extensions-dir 优先，其次 PS_EXTENSIONS_DIR）
};

} // namespace nextpilot::plotscope::code::workbench
