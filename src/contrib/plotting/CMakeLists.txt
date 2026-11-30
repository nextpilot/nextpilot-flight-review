find_package(Qt6 REQUIRED COMPONENTS Core)

# OBJECT 库：保证自注册 TU 一定参与链接（见 data/CMakeLists.txt 的说明）。
add_library(ps_contrib_plot OBJECT PlotModule.cpp PlotModule.h PlotDocument.cpp PlotDocument.h)
target_include_directories(ps_contrib_plot PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_contrib_plot PUBLIC ps_workbench_actions PRIVATE ps_minimal)
set_target_properties(ps_contrib_plot PROPERTIES AUTOMOC ON CXX_STANDARD 17 POSITION_INDEPENDENT_CODE ON)

# 呈现层（绘图画布等 QWidget）：单独产物，只被 GUI 链接，见 gui/CMakeLists.txt。
add_subdirectory(gui)
