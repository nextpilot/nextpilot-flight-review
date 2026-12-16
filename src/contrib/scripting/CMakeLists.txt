find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

if(NOT TARGET lua::lua)
    message(FATAL_ERROR "缺少 lua::lua 目标：主工程 CMakeLists.txt 需要先引入 3rdparty/lua")
endif()

# 脚本贡献。目录 = 职责分类：
#   commands/  ScriptDebugContribution：VSCode debug 命令 1:1 + Ribbon 入口
#   cli/       ScriptCliContribution：--script headless 执行入口
#   engines/   LuaEngine / FilterEngine / MarkerEngine：脚本运行期引擎
#   catalog/   FilterCatalogue / LuaScriptLibrary：内置过滤器与脚本目录
#   resources/ builtin_filters.luau 等素材
# .lua 编辑器由 Scintilla contribution 独占（priority 20），旧 LuaEditorWidget/Provider
# 与重复的 ScriptingContribution 已删除。
#
# engines/ 与 catalog/ 的机制由 commands/ScriptRuleContribution 接进命令总线
# （plot.markers.set / script.transform.eval）：dataload 的 data.marker 带 rule 参数、
# data.series 命中变换配方时经命令总线调用，模块间零实现头依赖；工作台最小闭包
# 不含这些引擎，命令面不存在时调用方优雅降级。

# FilterCatalogue 的 bundledBuiltinFiltersSource() 由 resources/BundledFilters.cpp.in 生成：
# 把 12 个内置 Luau 过滤器内嵌成 raw string；configure_file 生成 BundledFilters.cpp，
# FilterCatalogue 靠它拿到内置过滤器源码。
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/resources/builtin_filters.luau" _ps_bundled_filters_luau)
set(BUNDLED_FILTERS_LUA "${_ps_bundled_filters_luau}")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/resources/BundledFilters.cpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/BundledFilters.cpp" @ONLY)

add_library(ps_contrib_scripting OBJECT
    cli/ScriptCliContribution.cpp
    commands/ScriptDebugContribution.cpp
    commands/ScriptDebugContribution.h
    engines/LuaEngine.cpp
    engines/LuaEngine.h
)
target_include_directories(ps_contrib_scripting PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/cli
    ${CMAKE_CURRENT_SOURCE_DIR}/commands
    ${CMAKE_CURRENT_SOURCE_DIR}/engines
    ${CMAKE_CURRENT_SOURCE_DIR}/catalog
    ${CMAKE_SOURCE_DIR}/src/contrib/common/include
)
target_link_libraries(ps_contrib_scripting PUBLIC ps_minimal lua::lua Qt6::Widgets Qt6::Core)

# 以下机制只在全量模式编：LuaScriptLibrary.h 依赖 Transform.h（ps_uischema），而工作台
# 模式不编 contrib/common（无 uischema）。工作台模式保持 LuaEngine + 调试贡献的最小闭包。
if(NOT PS_WORKBENCH_ONLY)
    target_sources(ps_contrib_scripting PRIVATE
        catalog/FilterCatalogue.cpp
        catalog/FilterCatalogue.h
        catalog/LuaScriptLibrary.cpp
        catalog/LuaScriptLibrary.h
        commands/ScriptRuleContribution.cpp
        commands/ScriptRuleContribution.h
        engines/FilterEngine.cpp
        engines/FilterEngine.h
        engines/MarkerEngine.cpp
        engines/MarkerEngine.h
        ${CMAKE_CURRENT_BINARY_DIR}/BundledFilters.cpp
    )
    # ps_uischema 提供 Transform.h；它不在业务 target 前缀集合里，链接守卫不拦。
    target_link_libraries(ps_contrib_scripting PUBLIC ps_uischema)
endif()
set_target_properties(ps_contrib_scripting PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
