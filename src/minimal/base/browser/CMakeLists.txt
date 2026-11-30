# ps_base_browser：VSCode base/browser 的 UI 基件。
# 只放与平台无关的纯控件；任何 platform/workbench 依赖都不许进来。
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

add_library(ps_base_browser STATIC
    ui/compositebar/CompositeBar.cpp
    ui/compositebar/CompositeBar.h
    ui/actionbar/ActionBar.cpp
    ui/actionbar/ActionBar.h
    ui/iconRegistry/IconRegistry.cpp
    ui/iconRegistry/IconRegistry.h
)
target_include_directories(ps_base_browser PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/compositebar
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/actionbar
    ${CMAKE_CURRENT_SOURCE_DIR}/ui/iconRegistry)
target_link_libraries(ps_base_browser PUBLIC Qt6::Widgets Qt6::Gui Qt6::Core)
set_target_properties(ps_base_browser PROPERTIES AUTOMOC ON CXX_STANDARD 17 POSITION_INDEPENDENT_CODE ON)
