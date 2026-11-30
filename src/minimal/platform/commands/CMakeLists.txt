# ps_commands：命令 / 键位 / when 求值（VSCode platform/commands）。
#
# 纯数据 + 纯函数，无 Widgets、无上层依赖，headless 与 GUI 共用同一套命令语义。
# 权威清单只在这里；Ribbon 组、命令面板、上下文菜单、键位、视图标题栏都只是挂载点。
add_library(ps_commands STATIC
    src/CommandsRegistry.cpp
    src/ContextKeyService.cpp
    src/ContextKeyExpr.cpp
    src/KeybindingRegistry.cpp
    src/CommandService.cpp
    include/commands/CommandsRegistry.h
    include/commands/ContextKeyService.h
    include/commands/ContextKeyExpr.h
    include/commands/RawContextKey.h
    include/commands/KeybindingRegistry.h
    include/commands/CommandService.h
)
target_include_directories(ps_commands PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
# CommandService 实现 workbench::ICommands 与 intent::IIntentExecutor（同一张命令表
# 两个入口），因此本库公开依赖契约面；ps_workbench 不反向依赖 ps_commands，无环。
# QKeySequence（键位规范化）属 QtGui；不是 Widgets，headless 亦可链。
target_link_libraries(ps_commands PUBLIC Qt6::Core Qt6::Gui ps_workbench ps_foundation)
set_target_properties(ps_commands PROPERTIES CXX_STANDARD 17 AUTOMOC ON)
