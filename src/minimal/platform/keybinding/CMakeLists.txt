# ps_keybinding：键位注册 / 解析（VSCode platform/keybinding）。
#
# QKeySequence 属 QtGui（不是 Widgets），headless 亦可链。
# 不依赖 ps_commands：VSCode 的 platform/keybinding 不反向依赖命令库，
# 需要执行命令时由上层注入（审计 P2-13）。when 求值依赖 ps_contextkey。
add_library(ps_keybinding STATIC
    common/baseResolvedKeybinding.h
    common/keybinding.h
    common/keybindingResolver.cpp
    common/keybindingResolver.h
    common/keybindingsRegistry.cpp
    common/keybindingsRegistry.h
    common/resolvedKeybindingItem.cpp
    common/resolvedKeybindingItem.h
    common/usLayoutResolvedKeybinding.cpp
    common/usLayoutResolvedKeybinding.h
)
target_include_directories(ps_keybinding PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_keybinding PUBLIC Qt6::Core Qt6::Gui ps_foundation ps_contextkey)
set_target_properties(ps_keybinding PROPERTIES AUTOMOC ON)
