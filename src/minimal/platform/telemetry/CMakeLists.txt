# ps_telemetry（VSCode platform/telemetry 对位）：默认不上报的遥测接缝。
add_library(ps_telemetry STATIC
    src/NullTelemetryService.cpp
    include/telemetry/ITelemetryService.h
    include/telemetry/NullTelemetryService.h
)
target_include_directories(ps_telemetry PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_telemetry PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_telemetry PROPERTIES AUTOMOC OFF)
