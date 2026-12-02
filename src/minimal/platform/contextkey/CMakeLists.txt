# ps_contextkey：when 表达式与上下文键（VSCode platform/contextkey）。
#
# 纯数据 + 纯函数，无 Widgets、无上层依赖；headless 与 GUI 共用同一套 when 语义。
# 与 ps_commands 分开是审计 P2-13：VSCode 里 contextkey 是独立平台模块，
# 命令库只消费它（CommandsRegistry.h 的 whenExpr 返回 ContextKeyExpr）。
add_library(ps_contextkey STATIC
    src/ContextKeyService.cpp
    src/ContextKeyExpr.cpp
    include/contextkey/ContextKeyService.h
    include/contextkey/ContextKeyExpr.h
    include/contextkey/RawContextKey.h
)
target_include_directories(ps_contextkey PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_contextkey PUBLIC Qt6::Core ps_foundation)
set_target_properties(ps_contextkey PROPERTIES AUTOMOC ON)
