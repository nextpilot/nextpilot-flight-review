# 贡献数据与注册表按 VSCode 分三个库，不再用 ps_actions ps_contributions ps_views 一个大聚合库：
#   ps_actions        platform/actions/common —— MenuId / MenuRegistry
#   ps_contributions  workbench/common/contributions —— contributes 解析
#   ps_views          workbench/common/views —— ViewRegistry / ViewContainerLocation
# 纯头文件的 editor/lifecycle 不单独建库，由 include 根提供。
add_library(ps_actions STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../platform/actions/common/MenuId.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../platform/actions/common/MenuRegistry.cpp
)
target_include_directories(ps_actions PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_actions PUBLIC ps_foundation Qt6::Core Qt6::Gui)
set_target_properties(ps_actions PROPERTIES AUTOMOC ON)
target_compile_features(ps_actions PUBLIC cxx_std_17)

add_library(ps_contributions STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/contributions/ContributionParser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/contributions/WorkbenchContributionsRegistry.cpp
)
target_include_directories(ps_contributions PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_contributions PUBLIC ps_foundation ps_instantiation Qt6::Core)
target_compile_features(ps_contributions PUBLIC cxx_std_17)

add_library(ps_views STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/views/ViewRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/views/ViewsRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/views/ViewProviderRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/views/EditorResolverService.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/views/ViewContainerLocation.cpp
)
target_include_directories(ps_views PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_views PUBLIC ps_contributions ps_actions ps_commands ps_foundation Qt6::Core)
target_compile_features(ps_views PUBLIC cxx_std_17)

add_library(ps_workbench_common INTERFACE)
target_include_directories(ps_workbench_common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_workbench_common INTERFACE
    ps_instantiation ps_commands ps_actions ps_contributions ps_views ps_foundation ps_configuration ps_log ps_statusbar Qt6::Core)
target_compile_features(ps_workbench_common INTERFACE cxx_std_17)
