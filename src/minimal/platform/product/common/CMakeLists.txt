# ps_product：VSCode platform/product 的产品身份/配置面。
# 只描述产品（id/displayName/version/默认布局引用），不含任何业务分支。
add_library(ps_product STATIC
    ProductConfiguration.cpp
    ProductConfiguration.h
    PanelReferenceValidator.cpp
    PanelReferenceValidator.h
)
target_include_directories(ps_product PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ps_product PUBLIC Qt6::Core ps_foundation ps_actions ps_contributions ps_views)
set_target_properties(ps_product PROPERTIES CXX_STANDARD 17 AUTOMOC ON)
