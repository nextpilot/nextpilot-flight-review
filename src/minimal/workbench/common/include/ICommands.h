#pragma once

// vscode.commands 对位：命令＝registerCommand(id, handler)，handler 与命令是同一个东西。
// 服务 id "vscode.commands"，实现是 commands::CommandService。仓库不另起第二张命令表：
// 模块的 IIntentHandler 经 asCommandHandler 桥成 Handler 注册进同一张表；
// 执行链只有 CommandService::execute 一条（命令表 + 系统命令同一入口）。

#include "platform/commands/common/ICommandService.h"

namespace nextpilot::plotscope::workbench {

// 仓库统一错误结果（对齐 ViewActionService::ViewActionHandler 的签名口径）。
using nextpilot::plotscope::foundation::Result;

// commands::ICommandService 是命令面的唯一定义（platform/commands）。
// workbench 侧保留 ICommands 名称，供工作台部件与模块引用；它是同一接口的别名，
// 不另立第二张命令表。
using ICommands = ::nextpilot::plotscope::commands::ICommandService;

} // namespace nextpilot::plotscope::workbench
