#pragma once

namespace nextpilot::plotscope::code::workbench {

// 启动期控制台接回，逐条对位 Chromium `base::RouteStdioToConsole`
// （base/process/launch_win.cc）；VSCode 自己不调 AttachConsole，这一行为来自
// Electron Windows 入口 `shell/app/electron_main_win.cc` 的 wWinMain 以 false
// 调用它（`run_as_node || !IsEnvSet("ELECTRON_NO_ATTACH_CONSOLE")`）。
//
// 本仓 GUI 产物是 GUI 子系统（WIN32_EXECUTABLE），没有自己的控制台：从终端启动时
// 把 stdio 接回父进程已有的控制台，`--version` / `--help` 才有输出；双击启动
// （父进程 explorer 无控制台）与 stdout/stderr 已被重定向（ctest / `> f.txt`）
// 时都是空操作——已重定向的句柄被保留，重定向失效比看不到终端输出严重得多。
//
// |createConsoleIfNotFound| 对位 Chromium 同名参数：false 时接不上父控制台就放弃，
// 不新建控制台（Electron 传 false，本仓同样只传 false）；true 时双击这类启动会
// AllocConsole 弹一个新控制台窗口。
//
// 调用方负责豁免开关（对位 ELECTRON_NO_ATTACH_CONSOLE）：PS_NO_ATTACH_CONSOLE=1
// 时跳过本函数。
void routeStdioToConsole(bool createConsoleIfNotFound);

} // namespace nextpilot::plotscope::code::workbench
