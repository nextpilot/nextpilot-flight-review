# ps_telemetry_service（VSCode platform/telemetry 对位）：默认不上报的遥测接缝。
add_library(ps_telemetry_service STATIC
    src/NoopTelemetryService.cpp
    include/telemetry/ITelemetryService.h
    include/telemetry/NoopTelemetryService.h
)
target_include_directories(ps_telemetry_service PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_telemetry_service PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_telemetry_service PROPERTIES AUTOMOC OFF CXX_STANDARD 17)
