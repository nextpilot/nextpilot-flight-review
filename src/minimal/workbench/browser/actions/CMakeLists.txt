find_package(Qt6 REQUIRED COMPONENTS Core)

# ps_workbench_actions：VSCode workbench/browser/actions 的壳级动作声明。
# 只有骨架动作（文件/视图/帮助），业务动作由各 contrib 贡献。
add_library(ps_workbench_actions STATIC
    WorkbenchActions.cpp
    WorkbenchActions.h
)
target_include_directories(ps_workbench_actions PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_workbench_actions PUBLIC ps_workbench ps_actions ps_contributions ps_views Qt6::Core)
set_target_properties(ps_workbench_actions PROPERTIES AUTOMOC ON CXX_STANDARD 17)
