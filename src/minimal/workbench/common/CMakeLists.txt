# workbench/common 按实现把契约库拆成独立 target，目录名对齐模块名：
#   contributions/ —— ps_contributions（contributes 解析 + 注册表）
#   views/         —— ps_views（ViewRegistry / ViewContainerLocation）
# 注意：VSCode 的 workbench/common 是平铺 .ts + editor/，这里的子目录只是 C++ 一类一对
# .h/.cpp 的合理拆分，不是 VSCode 的“四桶”结构；不要把它写成对位 VSCode 目录。
# ps_actions（MenuId / MenuRegistry）的源与构建定义都在 platform/actions/common，不在此处。
# include/ 为契约头目录（ICommands / IConfigurationService / IThemeService 等存量接口），
# 经由 ps_workbench_common 的 INTERFACE include 根提供短路径引用。
# editor/ 为纯头目录（无 target），经 src/minimal 根以全路径引用，不单独建库。
add_subdirectory(contributions)
add_subdirectory(views)

add_library(ps_workbench_common INTERFACE)
target_include_directories(ps_workbench_common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_workbench_common INTERFACE
    ps_instantiation ps_commands ps_actions ps_contributions ps_views ps_foundation ps_configuration ps_log ps_statusbar Qt6::Core)
target_compile_features(ps_workbench_common INTERFACE cxx_std_17)
