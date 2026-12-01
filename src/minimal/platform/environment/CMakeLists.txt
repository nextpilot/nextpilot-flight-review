# ps_environment_service（VSCode platform/environment 对位）：只读运行环境事实。
add_library(ps_environment_service STATIC
    src/EnvironmentService.cpp
    include/environment/IEnvironmentService.h
    include/environment/EnvironmentService.h
)
target_include_directories(ps_environment_service PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_environment_service PUBLIC Qt6::Core ps_foundation ps_instantiation)
set_target_properties(ps_environment_service PROPERTIES AUTOMOC OFF CXX_STANDARD 17)
