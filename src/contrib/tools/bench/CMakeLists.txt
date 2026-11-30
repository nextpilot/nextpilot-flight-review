# GUI 百万行实测基准（手动跑，不进 ctest）：验证大数据量下渲染路径的内存与速度。
# 装配层目标，保留完整模块 / 工具箱 / 解析器链接；工作台目录里不再有这份源码。
add_executable(plotscope-gui-bench bench_gui.cpp)
target_link_libraries(plotscope-gui-bench PRIVATE
    ps_app
    ps_gui
    ps_gui_theme
    ps_widgets
    ps_contrib_dataset ps_contrib_dataset_gui ps_contrib_plot ps_contrib_plot_gui ps_contrib_scripting ps_contrib_scripting_gui ps_contrib_protocol ps_contrib_protocol_gui ps_contrib_analysis ps_contrib_settings ps_contrib_report ps_contrib_workspace
    ps_toolbox_common ps_toolbox_autopilot ps_toolbox_automotive ps_parser_mdf ps_parser_rosbag2 ps_parser_blf ps_parser_apbin ps_toolbox_robotics ps_toolbox_gnss
    ps_toolbox_automotive_gui
    ps_workbench_actions ps_context ps_recording Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(plotscope-gui-bench PROPERTIES AUTOMOC ON CXX_STANDARD 17)
