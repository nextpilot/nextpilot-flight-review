find_package(Qt6 REQUIRED COMPONENTS Core)

# 报告器官（headless）：只声明「报告」页的 UI 入口（纯数据 UiAction），
# 导出管线在呈现层 gui/。OBJECT 库保证自注册 TU 参与链接。
add_library(ps_contrib_report OBJECT
    ReportModule.cpp ReportModule.h)
target_include_directories(ps_contrib_report PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# contrib 业务包只许链 ps_minimal 一个骨架面：ReportModule 未使用 ps_workbench_actions 的任何
# 符号（MenuId/ActionBar 全无引用），PUBLIC 挂它属过度链接。MenuId 若要用，由 ps_minimal
# 公开面（已含 ps_workbench_actions）传递，不直接链契约层实现库。
target_link_libraries(ps_contrib_report PUBLIC ps_plotscope_base Qt6::Core PRIVATE ps_minimal)
set_target_properties(ps_contrib_report PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
