find_package(Qt6 REQUIRED COMPONENTS Core)

# ps_extension_points —— 扩展点注册机制（对位基准 platform/extensions/common/extensionsRegistry.ts）。
#
# 单独立库而不是并进 ps_contributions：机制被骨架与业务两侧共同消费（dataset 的数据格式
# 表要声明并订阅它），并进 workbench 的 contributes 库会把业务侧拖上一个 workbench 依赖。
# 本库只认"扩展点 id + 原始 JSON"，不认识任何键的字段语义。
add_library(ps_extension_points STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/extensionsRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/extensionsRegistry.h
)
target_include_directories(ps_extension_points PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_extension_points PUBLIC Qt6::Core)
target_compile_features(ps_extension_points PUBLIC cxx_std_17)
