#pragma once

// MCP stdio 传输层 + CLI/command 接入。
//
// 挂载方式（VSCode command 契约）：入口 startup() 后经全局 commandsRegistry
// 执行 mcp.startStdio，进入 newline-delimited JSON-RPC 2.0 over stdin/stdout 循环。
// 入口只认识这一条 command id，不 include contrib 头、不认识任何 MCP 实现——
// 因此零业务壳 plotscope-minimal（未链本包）仍能独立构建，未注册时优雅降级。
//
// 三个自动化入口共用同一套 headless command 能力面：
//   CLI --script → app.call / Lua app.call / MCP tools/call → ICommandService。

#include <QString>

namespace nextpilot::plotscope::mcp {

// 入口触发 stdio 循环的 command id（注册在 mcp_cli.cpp 的静态 contribution）。
QString mcpStartStdioCommandId();

// CLI flag 名（静态注册在 mcp_cli.cpp，help 文案里可见）。
const char *mcpCliFlag();

} // namespace nextpilot::plotscope::mcp
