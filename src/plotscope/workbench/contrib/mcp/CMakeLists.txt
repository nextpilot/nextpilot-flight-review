find_package(Qt6 REQUIRED COMPONENTS Core)

# MCP stdio 桥 + AI 工具门面（本产品本地扩展）。
# 职责：把 headless command 能力面经 MCP (Model Context Protocol) 暴露给外部代理。
#   - mcp_bridge.cpp   协议语义（纯函数：JSON-RPC 2.0 ↔ ai.tools.* 命令）
#   - AiToolsCommands  白名单门面（工具名 → data.*/script.*/plot.* command id）
#   - mcp_cli.cpp      stdio 传输 + --mcp CLI flag + workbench contribution
# 依赖：只链 ps_minimal 公开面（commands / cliCommands / contributions 契约），
# 不链 ps_workbench_browser 实现、不认识任何具体业务包——业务全经 command id 动态转发。
# OBJECT 库：contribution 与 CLI flag 靠静态对象自注册，静态库会丢弃未引用 TU。
add_library(ps_contrib_mcp OBJECT
    mcp_bridge.h
    mcp_bridge.cpp
    AiToolsCommands.h
    AiToolsCommands.cpp
    mcp_cli.h
    mcp_cli.cpp
)
target_include_directories(ps_contrib_mcp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_contrib_mcp PUBLIC ps_minimal ps_plotscope_base Qt6::Core)
set_target_properties(ps_contrib_mcp PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
