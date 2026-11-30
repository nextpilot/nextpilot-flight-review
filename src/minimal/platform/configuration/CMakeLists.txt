# ps_configuration（VSCode platform/configuration 对位）：单一配置存储。
add_library(ps_configuration STATIC
    src/ConfigurationService.cpp
    include/configuration/ConfigurationService.h
)
target_include_directories(ps_configuration PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_configuration PUBLIC Qt6::Core ps_foundation)
set_target_properties(ps_configuration PROPERTIES AUTOMOC ON CXX_STANDARD 17)
