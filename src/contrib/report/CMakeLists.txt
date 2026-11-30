find_package(Qt6 REQUIRED COMPONENTS Core)

# 报告器官（headless）：只声明「报告」页的 UI 入口（纯数据 UiAction），
# 导出管线在呈现层 gui/（D18a）。OBJECT 库保证自注册 TU 参与链接。
add_library(ps_contrib_report OBJECT
    ReportModule.cpp ReportModule.h)
target_include_directories(ps_contrib_report PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_contrib_report PUBLIC ps_workbench_actions ps_context Qt6::Core PRIVATE ps_minimal)
set_target_properties(ps_contrib_report PROPERTIES AUTOMOC ON CXX_STANDARD 17 POSITION_INDEPENDENT_CODE ON)

add_subdirectory(gui)
