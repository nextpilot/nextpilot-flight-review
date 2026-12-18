find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

# fastplot 绘图库：只依赖 Qt Widgets，绘图页贡献与画布预览共用。
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/common/chart/fastplot" "${CMAKE_CURRENT_BINARY_DIR}/common/chart/fastplot")

# 绘图页：普通 Workbench Contribution，声明 customEditor 并注册 provider。
# 目录 = 职责分类：editors/ 编辑器三件套；commands/ 命令层（Ribbon + 33 命令）；
# views/ 绘图页运行时组件（时间轴/网格弹窗/播放引擎/视图状态）；cli/ CLI 贡献点。
# 只链 ps_minimal 公开面 + fastplot，不链外壳实现、不链意图层与数据集门面。
add_library(ps_contrib_plot OBJECT
    cli/PlotCliContribution.cpp
    commands/PlotCommands.cpp commands/PlotCommands.h
    editors/PlotEditorContribution.cpp editors/PlotEditorContribution.h
    editors/PlotEditorProvider.cpp editors/PlotEditorProvider.h
    editors/PlotEditorWidget.cpp editors/PlotEditorWidget.h
    views/GridPickPopup.cpp views/GridPickPopup.h
    views/PlaybackEngine.cpp views/PlaybackEngine.h
    views/TimelineWidget.cpp views/TimelineWidget.h
    views/ViewState.cpp views/ViewState.h
)
target_include_directories(ps_contrib_plot PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/cli
    ${CMAKE_CURRENT_SOURCE_DIR}/commands
    ${CMAKE_CURRENT_SOURCE_DIR}/editors
    ${CMAKE_CURRENT_SOURCE_DIR}/views)
target_link_libraries(ps_contrib_plot PUBLIC ps_minimal ps_plotscope_base fastplot Qt6::Widgets Qt6::Core PRIVATE ps_minimal)
set_target_properties(ps_contrib_plot PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
