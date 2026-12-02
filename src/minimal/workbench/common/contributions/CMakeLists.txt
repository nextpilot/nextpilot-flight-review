# ps_contributions —— contributes 解析 + WorkbenchContributionsRegistry
# 本目录对位 VSCode workbench/common/contributions.ts 模块；C++ 一类一对 .h/.cpp，
# 故落在同名目录，属合理拆分，不代表 VSCode 存在同名子目录。
add_library(ps_contributions STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/ContributionParser.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/WorkbenchContributionsRegistry.cpp
)
target_include_directories(ps_contributions PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_contributions PUBLIC ps_foundation ps_instantiation Qt6::Core)
target_compile_features(ps_contributions PUBLIC cxx_std_17)
