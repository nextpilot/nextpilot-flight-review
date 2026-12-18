find_package(Qt6 REQUIRED COMPONENTS Core)

# ps_dataformat —— 数据格式身份表（对位基准 LanguagesRegistry 的数据面版本）。
#
# 分工：本库只维护格式身份表（声明 → 后缀/首行索引、合并与卸载），**不认识扩展点机制**
# （对位 editor 侧不认识 workbench 的 languagesExtPoint）。扩展点 `datatypes` 的注册与消费
# 在工作台层（workbench/contrib/dataload 的 FormatDiscoveryContribution），它把机制收到的
# 声明按 owner 喂进本表。
# 自带通用格式（csv / pspx / customProtocol）、toolbox 内置扩展、将来的外置插件
# 都声明到同一份表，只差注册时机（对位基准 basic-languages 与扩展共用 LanguagesRegistry）。
#
# 不含解析执行：字节 → 批仍由 ps_parser_core 的 parserProviders 承担，本库只管身份。
add_library(ps_dataformat STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/DataFormatRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DataFormatContribution.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DataFormatRegistry.h
)
target_include_directories(ps_dataformat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_dataformat PUBLIC ps_plotscope_base Qt6::Core ps_foundation)
target_compile_features(ps_dataformat PUBLIC cxx_std_17)
