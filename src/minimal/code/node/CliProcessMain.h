#pragma once

// minimal CLI 的进程执行器：对位 VSCode `cliProcessMain.ts` 的 `CliMain`。
// 入口只负责解析参数和处理 help/version；扩展列表、状态等进程内命令在这里执行。

#include "CliArgs.h"

namespace nextpilot::plotscope::code::cli {

class CliProcessMain
{
public:
    int run(const CliArgs &args);

private:
    int listExtensions(const CliArgs &args) const;
    int printStatus(const CliArgs &args) const;
};

} // namespace nextpilot::plotscope::code::cli
