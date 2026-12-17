#pragma once

// AI/MCP 工具门面：把现有 headless command 暴露成白名单工具目录。
// 三个自动化入口（CLI/Lua/MCP）共用同一套命令能力面，这里只做"工具名 → command id"的
// 白名单映射与参数 schema，不重写任何业务逻辑（业务仍在 data.*/script.*/plot.* 命令里）。
// 对位已退役的 AIToolsHandler，但走新的 CommandsRegistry 契约，不依赖 App/Intent。

#include "base/common/lifecycle.h"

#include <QJsonArray>

#include <memory>

namespace nextpilot::plotscope::commands {
class CommandsRegistry;
}

namespace nextpilot::plotscope::mcp {

// 工具目录（静态数据，headless 可见）。read_series 是脚本/代理做统计的数据出口。
const QJsonArray &toolCatalogJson();

// 把 ai.tools.list / ai.tool.call / ai.status 注册进 registry。
// 返回的每个 disposable 对应一条命令注册，调用方 dispose 时精确撤销。
QList<std::shared_ptr<base::IDisposable>> registerAiToolCommands(commands::CommandsRegistry &registry);

} // namespace nextpilot::plotscope::mcp
