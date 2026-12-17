# ps_debug —— debug common 契约与实现（State / Breakpoint / DebugModel / IDebugService）。
# 对位 VSCode src/vs/workbench/contrib/debug/common/debug.ts + debugModel.ts：
# 源与构建定义同处 contrib/debug/common，不指回 workbench/browser（那是空壳桶做法）。
# 由 ps_minimal INTERFACE 导出，contrib（scripting）、内置编辑器 ps_editor_scintilla 与外壳 browser 均可链。
add_library(ps_debug STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/debug.h
    ${CMAKE_CURRENT_SOURCE_DIR}/debugModel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/debugModel.h
    ${CMAKE_CURRENT_SOURCE_DIR}/replModel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/replModel.h
)
target_include_directories(ps_debug PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_debug PUBLIC ps_instantiation ps_foundation Qt6::Core)
set_target_properties(ps_debug PROPERTIES AUTOMOC ON)
target_compile_features(ps_debug PUBLIC cxx_std_17)
