find_package(Qt6 REQUIRED COMPONENTS Core)

# 卫导领域包：预留位，格式平移时在此目录追加驱动即可，不改其他代码。
# 只保留活跃 NmeaMessageParser；GnssPack 依赖已删旧架构，死代码已删。
add_library(ps_toolbox_gnss OBJECT
    NmeaMessageParser.cpp
    NmeaMessageParser.h
)
target_include_directories(ps_toolbox_gnss PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_toolbox_gnss PUBLIC ps_context ps_parser)
set_target_properties(ps_toolbox_gnss PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
