# ps_environment（VSCode platform/environment 对位）：只读运行环境事实。
add_library(ps_environment STATIC
    src/EnvironmentService.cpp
    include/environment/IEnvironmentService.h
    include/environment/EnvironmentService.h
)
target_include_directories(ps_environment PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_environment PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_environment PROPERTIES AUTOMOC OFF)
