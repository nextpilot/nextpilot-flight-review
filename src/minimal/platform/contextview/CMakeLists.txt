# ps_contextview（VSCode platform/contextview 对位）：右键菜单宿主契约 + QMenu 弹出实现。
# 基准 browser/contextMenuService.ts + contextView.ts；只做弹出与命令反射，不裁决业务。
add_library(ps_contextview STATIC
    browser/contextView.h
    browser/contextMenuService.h
    browser/contextMenuService.cpp
)
target_include_directories(ps_contextview PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_contextview PUBLIC Qt6::Core Qt6::Gui Qt6::Widgets ps_foundation ps_instantiation)
set_target_properties(ps_contextview PROPERTIES AUTOMOC ON)
target_compile_features(ps_contextview PUBLIC cxx_std_17)
