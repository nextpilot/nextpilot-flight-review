# fastplot —— 独立绘图库（只依赖 Qt Widgets，不依赖 ng/core）
#
# 设计要点：
#   - 零拷贝：曲线只持数据指针，不复制（P2 起）
#   - 像素列聚合：按屏幕像素列取 min/max，不逐点描线（P2 起）
#   - 图层缓存：网格/轴画进 QPixmap，视口变化才重画
#
# 只允许 GUI 侧（ps_workbench_browser / GUI 测试）链接；CLI（plotscope）不链。

add_library(fastplot STATIC
    Viewport.cpp
    ScaleDiv.cpp
    Axis.cpp
    Axes.cpp
    Legend.cpp
    CursorReadoutOverlay.cpp
    ABMeasureOverlay.cpp
    BookmarkOverlay.cpp
    MarkerOverlay.cpp
    StateBandOverlay.cpp
    CrosshairOverlay.cpp
    Line.cpp
    LodCache.cpp
    Zoomer.cpp
    Panner.cpp
    Picker.cpp
    Instrument.cpp
    AttitudeIndicator.cpp
    CompassRose.cpp
    DialGauge.cpp
    TrackPlot.cpp
    Trajectory3D.cpp
    WaterfallPlot.cpp
    Bar.cpp
    Histogram.cpp
    Spectrum.cpp
    Figure.cpp
    # 头文件必须列进 sources，AUTOMOC 才会为带 Q_OBJECT 的类生成 moc。
    fastplot/Viewport.h
    fastplot/ScaleDiv.h
    fastplot/Axis.h
    fastplot/Axes.h
    fastplot/Overlay.h
    fastplot/CursorReadoutOverlay.h
    fastplot/ABMeasureOverlay.h
    fastplot/BookmarkOverlay.h
    fastplot/MarkerOverlay.h
    fastplot/StateBandOverlay.h
    fastplot/CrosshairOverlay.h
    fastplot/Legend.h
    fastplot/StateColors.h
    fastplot/SemanticColors.h
    fastplot/PlotWidget.h
    fastplot/PlotData.h
    fastplot/Artist.h
    fastplot/Line.h
    fastplot/Curve.h
    fastplot/LodCache.h
    fastplot/Zoomer.h
    fastplot/Panner.h
    fastplot/Picker.h
    fastplot/Instrument.h
    fastplot/AttitudeIndicator.h
    fastplot/CompassRose.h
    fastplot/DialGauge.h
    fastplot/TrackPlot.h
    fastplot/Trajectory3D.h
    fastplot/WaterfallPlot.h
    fastplot/Bar.h
    fastplot/BarChart.h
    fastplot/Histogram.h
    fastplot/Spectrum.h
    fastplot/SpectrumPlot.h
    fastplot/Figure.h
)

target_include_directories(fastplot PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(fastplot PUBLIC Qt6::Widgets Qt6::Gui Qt6::Core)

set_target_properties(fastplot PROPERTIES
    AUTOMOC ON
    POSITION_INDEPENDENT_CODE ON
)

# 手动基准（不进 ctest）：优化前后对比数据采集。
add_executable(fastplot-bench bench/fastplot_bench.cpp)
target_link_libraries(fastplot-bench PRIVATE fastplot)
set_target_properties(fastplot-bench PROPERTIES AUTOMOC ON)
