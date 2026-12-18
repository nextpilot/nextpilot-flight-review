find_package(Qt6 REQUIRED COMPONENTS Core)

# ps_dataformat —— 数据格式身份表（对位基准 LanguagesRegistry 的数据面版本）。
#
# 分工：骨架 ps_extension_points 提供通用扩展点机制（按扩展点 id 收集原始声明，
# 不认识任何键的字段语义）；数据格式是 plotscope 声明的自有扩展点，本库解释其字段语义、
# 建后缀/首行索引、维护合并与卸载，是「某文件用哪个格式」的唯一真相。
# 自带通用格式（csv / pspx / customProtocol）、toolbox 内置扩展、将来的外置插件
# 都声明到同一份表，只差注册时机（对位基准 basic-languages 与扩展共用 LanguagesRegistry）。
#
# 不含解析执行：字节 → 批仍由 ps_parser_core 的 parserProviders 承担，本库只管身份。
add_library(ps_dataformat STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/DataFormatRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/include/DataFormatContribution.h
    ${CMAKE_CURRENT_SOURCE_DIR}/include/DataFormatRegistry.h
)
target_include_directories(ps_dataformat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_dataformat PUBLIC Qt6::Core ps_extension_points ps_foundation)
target_compile_features(ps_dataformat PUBLIC cxx_std_17)
