#pragma once

namespace nextpilot::plotscope::code::workbench {

// 对位 VSCode `Code.exe` 的启动期控制台接回：GUI 子系统产物没有自己的控制台，
// 从终端启动时把本进程挂到父进程已有的控制台上，`--version` / `--help` 才有输出；
// 双击启动（父进程是 explorer，无控制台）与 stdout/stderr 已被重定向时都是空操作。
void attachParentConsole();

} // namespace nextpilot::plotscope::code::workbench
