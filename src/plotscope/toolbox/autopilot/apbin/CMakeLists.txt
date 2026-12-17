find_package(Qt6 REQUIRED COMPONENTS Core)

# OBJECT 库：保证自注册 TU 一定参与链接（见 common/CMakeLists.txt 的说明）。
# ApbinFormatParser（格式声明）+ ApbinParser（SPI 执行）并留；ApbinPack 旧机制已删。
add_library(ps_parser_apbin OBJECT
    ApbinParser.cpp
    ApbinFormatParser.cpp
)
target_include_directories(ps_parser_apbin PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_parser_apbin PUBLIC ps_context ps_parser)
set_target_properties(ps_parser_apbin PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
