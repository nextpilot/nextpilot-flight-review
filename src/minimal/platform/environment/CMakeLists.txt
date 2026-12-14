# ps_environment（VSCode platform/environment 对位）：只读运行环境事实。
add_library(ps_environment STATIC
    common/environmentService.cpp
    common/environmentService.h
    common/environment.h
    # VSCode platform/environment 对位：argv.ts 的 common/node 两层逐字移植。
    common/argv.h
    node/argv.h
    node/argv.cpp
)
target_include_directories(ps_environment PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_environment PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_environment PROPERTIES AUTOMOC OFF)
