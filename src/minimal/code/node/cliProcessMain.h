#pragma once

// headless CLI 的进程执行器：对位 VSCode `cliProcessMain.ts` 的 `CliMain`。
// 入口只负责解析参数和处理 help/version；扩展列表、进程诊断等进程内命令在这里执行。
// 注：--status 在 VSCode 走 GUI 分支（多实例 IPC 取已运行实例诊断），本产品是单进程应用，
// 改为在这里直接采集自身进程/环境诊断；字段对齐 diagnosticsService.ts，分流语义属本地适配。

#include "cliArgs.h"

#include <QTextStream>

namespace nextpilot::plotscope::code::cli {

// 贡献清单诊断输出（本产品本地命令 --contributions，VSCode 无对应物）：
// GUI 入口在起窗口前、headless CLI 在进程内共用这一份；--status 走 CliMain::printStatus，
// 两者共享 buildContributionDiagnostic() 数据源但输出格式不同。
int printContributionDiagnostic(QTextStream &out);

class CliMain
{
public:
    int run(const CliArgs &args);

private:
    int listExtensions(const CliArgs &args) const;
    int printStatus(const CliArgs &args) const;
    // 对位 VSCode cli.ts:148-220 --file-write：读 argsFile JSON {source,target}，校验后原子写。
    int fileWrite(const CliArgs &args) const;
};

} // namespace nextpilot::plotscope::code::cli
