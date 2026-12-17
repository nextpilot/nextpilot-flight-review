#pragma once

// MCP stdio 桥的协议语义层（纯函数，无 IO，便于单测）。
//
// 三个自动化入口共用同一套 headless command 能力面：
//   - CLI  --script <file.lua>  → Lua 脚本里 app.call(...)
//   - Lua  app.call(id, params) → ICommandService::executeCommand
//   - MCP  tools/call           → 本桥 → ICommandService::executeCommand
// 本文件只做 JSON-RPC 2.0 语义，不依赖任何已删的 App/Intent 老机制。
//
// 支持的 method：
//   initialize                → 协议版本 + serverInfo + tools 能力
//   ping                      → {}
//   tools/list                → ai.tools.list 命令的目录转 MCP inputSchema
//   tools/call                → ai.tool.call 命令（白名单），执行错误走 result.isError
// 其余 method → JSON-RPC error -32601。notification（无 id）不回包。

#include <QJsonObject>
#include <QJsonValue>
#include <QString>

namespace nextpilot::plotscope::commands {
class ICommandService;
}

namespace nextpilot::plotscope::mcp {

// 处理一条 JSON-RPC 请求。commands 为 headless 命令服务（由调用方注入，
// 典型是 Workbench 启动后的 CommandService）；空响应表示 notification，不回包。
QJsonObject handleRequest(const QJsonObject &req, commands::ICommandService &commands);

// 构造 JSON-RPC 错误响应（id 可为 null）。传输层解析失败时也用它回 -32700。
QJsonObject errorResponse(const QJsonValue &id, int code, const QString &message);

} // namespace nextpilot::plotscope::mcp
