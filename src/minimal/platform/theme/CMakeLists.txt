find_package(Qt6 REQUIRED COMPONENTS Core Gui)

# ps_theme：VSCode platform/theme/common 的纯 token 面（无 Widgets、无业务）。
# 业务参数表单/属性面板已迁业务层 uischema。
# 对位 VSCode vs/platform/theme/common：源与头同处 common/，无 include/ 容器。
# IThemeService/ThemeService 的跨层归位留待 3/4，本步只搬 token 头位置。
add_library(ps_theme STATIC
    common/ThemeTokens.cpp
    common/ThemeTokens.h
    common/TokenTheme.cpp
    common/TokenTheme.h
)
target_include_directories(ps_theme PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_theme PUBLIC Qt6::Core Qt6::Gui ps_foundation)
set_target_properties(ps_theme PROPERTIES AUTOMOC ON)
