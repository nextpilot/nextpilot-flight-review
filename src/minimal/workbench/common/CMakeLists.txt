# workbench/common 源平铺，对位基准 workbench/common 的平铺 .ts（contributions.ts / views.ts /
# theme.ts…），不再用同名子目录装 CMakeLists（那是 C++ 一类一对 target 的历史拆分，基准无此结构）。
# 各 target 的 add_library 定义就写在本文件，源路径为同级 ../ 不再多一层。
# ps_actions（MenuId / MenuRegistry）的源与构建定义都在 platform/actions/common，不在此处。
# include/ 为契约头目录（ICommands / IConfigurationService / IThemeService 等存量接口），
# 经由 ps_workbench_common 的 INTERFACE include 根提供短路径引用。
# editor/ —— ps_editor_group_model（EditorGroupModel 状态机），对位基准 workbench/common/editor/editorGroupModel.ts。
# editorInput.h 仍为纯契约头（并入 ps_editor_group_model 的 include 面），本子目录单独建库。

# ps_contributions —— contributes 解析 + Workbench 命令注册表，对位基准 workbench/common/contributions.ts。
add_library(ps_contributions STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/contributions.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/contributions.h
    # CLI 命令贡献点（本产品本地扩展，对位 commandsRegistry 的进程级注册）：
    # 放这里而非 code/node，是为让 src/plotscope/workbench/contrib 能合法 include workbench/common/cliCommands.h。
    ${CMAKE_CURRENT_SOURCE_DIR}/cliCommands.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/cliCommands.h
    # contributes 声明层：已 1:1 归位到 platform/extensions/common/extensions.{h,cpp}
    # （对位基准 extensions.ts 的 IExtensionContributions 家族）；仍由本 target 编译，
    # 因头内承载三个 editor 层产品字段（actions/activities/themeTokens）。
    ${CMAKE_SOURCE_DIR}/src/minimal/platform/extensions/common/extensions.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/platform/extensions/common/extensions.h
)
target_include_directories(ps_contributions PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
# isKnownMenuPlace（menus extension point 的 place 白名单）由 ps_actions 提供；显式直链。
# extensions.cpp 经 parseScope 解析 contributes.configuration.scope，声明在 ps_configuration。
target_link_libraries(ps_contributions PUBLIC ps_foundation ps_instantiation ps_actions ps_configuration Qt6::Core)
target_compile_features(ps_contributions PUBLIC cxx_std_17)

# ps_views —— ViewsRegistry / ViewProviderRegistry / EditorResolverService / ViewContainerLocation，
# 对位基准 workbench/common/views.ts（三个独立 registry/service，无聚合 facade）。
add_library(ps_views STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/views.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/views.h
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/editor/browser/editorResolverService.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/services/editor/browser/editorResolverService.h
)
target_include_directories(ps_views PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_views PUBLIC ps_contributions ps_actions ps_commands ps_foundation Qt6::Core)
target_compile_features(ps_views PUBLIC cxx_std_17)

add_subdirectory(editor)

add_library(ps_workbench_common INTERFACE)
target_include_directories(ps_workbench_common INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_workbench_common INTERFACE
    ps_instantiation ps_commands ps_actions ps_contributions ps_views ps_foundation ps_configuration ps_log ps_statusbar Qt6::Core)
target_compile_features(ps_workbench_common INTERFACE cxx_std_17)
