find_package(Qt6 REQUIRED COMPONENTS Core Gui)

# ps_theme：VSCode platform/theme/common 的纯 token 面（无 Widgets、无业务）。
# 业务参数表单/属性面板已迁业务层 uischema。
add_library(ps_theme STATIC
    src/ThemeTokens.cpp
    include/ThemeTokens.h
    src/TokenTheme.cpp
    include/TokenTheme.h
)
target_include_directories(ps_theme PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(ps_theme PUBLIC Qt6::Core Qt6::Gui ps_foundation)
set_target_properties(ps_theme PROPERTIES CXX_STANDARD 17 AUTOMOC ON)
