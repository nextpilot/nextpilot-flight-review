find_package(Qt6 REQUIRED COMPONENTS Core)

# OBJECT 库：保证自注册 TU 一定参与链接（见 common/CMakeLists.txt 的说明）。
# UlogFormatParser（格式声明）+ UlogStreamParser（SPI 执行）并留；AutopilotPack 旧机制已删。
add_library(ps_toolbox_autopilot OBJECT
    UlogFormatParser.cpp
    UlogFormatParser.h
    UlogStreamParser.cpp
)
target_include_directories(ps_toolbox_autopilot PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_toolbox_autopilot PUBLIC ps_context ps_parser)
set_target_properties(ps_toolbox_autopilot PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
