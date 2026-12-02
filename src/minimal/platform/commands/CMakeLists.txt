# ps_commands：命令表与执行（VSCode platform/commands）。
#
# when 求值（contextkey）与键位（keybinding）已按 VSCode 模块边界拆到
# ps_contextkey / ps_keybinding（审计 P2-13）；本库只消费 contextkey。
#
# 纯数据 + 纯函数，无 Widgets、无上层依赖，headless 与 GUI 共用同一套命令语义。
# 权威清单只在这里；Ribbon 组、命令面板、上下文菜单、键位、视图标题栏都只是挂载点。
# 对位 VSCode vs/platform/commands/common：源与头同处 common/，无 include/<mod>/ 容器。
add_library(ps_commands STATIC
    common/CommandsRegistry.cpp
    common/CommandService.cpp
    common/CommandsRegistry.h
    common/CommandService.h
    common/ICommandService.h
)
target_include_directories(ps_commands PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
# CommandService 实现 commands::ICommandService；平台层不认识 workbench。
# QKeySequence（键位规范化）属 QtGui；不是 Widgets，headless 亦可链。
target_link_libraries(ps_commands PUBLIC Qt6::Core Qt6::Gui ps_foundation ps_contextkey)
set_target_properties(ps_commands PROPERTIES AUTOMOC ON)
