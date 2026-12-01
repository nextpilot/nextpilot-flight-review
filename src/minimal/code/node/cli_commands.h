#pragma once

namespace nextpilot::plotscope::code::cli {

class CliProcessMain;

// minimal 自带命令的唯一登记点；新增 minimal 命令只改这里，不改 cli_main.cpp。
void registerCliCommands(CliProcessMain &process);

} // namespace nextpilot::plotscope::code::cli
