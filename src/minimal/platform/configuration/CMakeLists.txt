# ps_configuration（VSCode platform/configuration 对位）：单一配置存储。
# 对位 VSCode vs/platform/configuration/common：源与头同处 common/，无 include/<mod>/ 容器。
add_library(ps_configuration STATIC
    common/ConfigurationService.cpp
    common/ConfigurationService.h
)
target_include_directories(ps_configuration PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_configuration PUBLIC Qt6::Core ps_foundation)
set_target_properties(ps_configuration PROPERTIES AUTOMOC ON)
