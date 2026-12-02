# ps_keybinding：键位规范化 / 冲突 / 绑定（VSCode platform/keybinding）。
#
# QKeySequence 属 QtGui（不是 Widgets），headless 亦可链。
# 不依赖 ps_commands：VSCode 的 platform/keybinding 不反向依赖命令库，
# 需要执行命令时由上层注入（审计 P2-13）。
add_library(ps_keybinding STATIC
    src/KeybindingsRegistry.cpp
    include/keybinding/KeybindingsRegistry.h
)
target_include_directories(ps_keybinding PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_keybinding PUBLIC Qt6::Core Qt6::Gui ps_foundation)
set_target_properties(ps_keybinding PROPERTIES AUTOMOC ON)
