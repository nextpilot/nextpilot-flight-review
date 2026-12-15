# ps_actions —— actions.h/.cpp（MenuId + MenuRegistry，对位基准 actions.ts）
# 对位 VSCode src/vs/platform/actions/common/actions.ts：源与构建定义同处 platform/actions/common，
# 不再由 workbench/common 以相对路径指回（那是空壳桶做法）。
add_library(ps_actions STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/actions.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/actions.h
    # place→MenuId 单表（对位基准 workbench/services/actions/common/menusExtensionPoint.ts，
    # 已按基准归位到 workbench 子树，仍由本 target 编译——与 actions.h 同模块、保持 Link 关系不变）
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/actions/common/menusExtensionPoint.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/actions/common/menusExtensionPoint.h
    ${CMAKE_CURRENT_SOURCE_DIR}/menuService.cpp
)
target_include_directories(ps_actions PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
# registerAction2 调用 CommandsRegistry（命令 handler + 元数据登记）与 KeybindingsRegistry
# （键位规则），对位 VSCode actions.ts 对 commands.ts / keybindingsRegistry.ts 的依赖；
# ps_commands / ps_keybinding 都不反向依赖 ps_actions，无环。
target_link_libraries(ps_actions PUBLIC ps_foundation ps_commands ps_keybinding ps_instantiation Qt6::Core Qt6::Gui)
set_target_properties(ps_actions PROPERTIES AUTOMOC ON)
target_compile_features(ps_actions PUBLIC cxx_std_17)
