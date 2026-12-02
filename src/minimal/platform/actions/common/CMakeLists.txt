# ps_actions —— MenuId / MenuRegistry
# 对位 VSCode src/vs/platform/actions/common/actions.ts：源与构建定义同处 platform/actions/common，
# 不再由 workbench/common 以相对路径指回（那是空壳桶做法）。
add_library(ps_actions STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/MenuId.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MenuRegistry.cpp
)
target_include_directories(ps_actions PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_actions PUBLIC ps_foundation Qt6::Core Qt6::Gui)
set_target_properties(ps_actions PROPERTIES AUTOMOC ON)
target_compile_features(ps_actions PUBLIC cxx_std_17)
