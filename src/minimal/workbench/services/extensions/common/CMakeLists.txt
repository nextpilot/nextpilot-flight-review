find_package(Qt6 REQUIRED COMPONENTS Core Gui)

# ps_extension_points —— 扩展点注册机制 + 扩展描述注册表
# （对位基准 workbench/services/extensions/common/extensionsRegistry.ts 与
# extensionDescriptionRegistry.ts）。
#
# 位置照基准：扩展点注册表属 workbench 的扩展服务，不在 platform。platform 的
# contributes 解析层不认识任何扩展点键，只把整份 contributes 原样留给 workbench 侧分发
# （对位基准 AbstractExtensionService._doHandleExtensionPoints）。
#
# 单独立库而不是并进 ps_workbench_browser：机制被业务侧复用（数据引擎的格式注册表要声明并消费
# 自己的扩展点），并进大库会把业务拖上整个工作台闭包。
# 本库只认"扩展点 id + 原始 JSON"，不认识任何键的字段语义；依赖取其声明面
# （workbench/services/extensions/common/extensions.h 的 ExtensionPointContribution，
# 对位基准 extensions.ts:361），不引工作台实现。
add_library(ps_extension_points STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/extensionsRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/extensionsRegistry.h
    ${CMAKE_CURRENT_SOURCE_DIR}/extensionDescriptionRegistry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/extensionDescriptionRegistry.h
)
target_include_directories(ps_extension_points PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_extension_points PUBLIC Qt6::Core Qt6::Gui ps_contributions)
target_compile_features(ps_extension_points PUBLIC cxx_std_17)
