find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# ps_workbench_contrib —— workbench/contrib 下与内置编辑器装配相关的自注册 TU。
#
# 目录对位（VSCode 1.148.0）：
#   contrib/files/browser/editors/textFileEditor.ts     -> files/browser/editors/textFileEditor
#   contrib/files/browser/files.contribution.ts          -> files/browser/files.contribution
#   contrib/codeEditor/browser/toggleWordWrap.ts         -> codeEditor/browser/toggleWordWrap
#   contrib/debug/browser/breakpointEditorContribution.ts -> debug/browser/breakpointEditorContribution
#   contrib/debug/browser/debug.contribution.ts          -> debug/browser/debug.contribution
#
# 方向：workbench 依赖 editor 是基准方向（src/vs/workbench 可 import src/vs/editor）；
# 反向不成立，故这些 TU 不能留在 ps_editor_scintilla，统一由本库承载。
# 单独成库而非并进 ps_workbench_browser：编辑器测试只需本库即可拿到 provider/命令注册，
# 不必把 ADS + SARibbon 外壳整个链进测试进程。
add_library(ps_workbench_contrib OBJECT
    files/browser/editors/textFileEditor.cpp
    files/browser/editors/textFileEditor.h
    files/browser/files.contribution.cpp
    codeEditor/browser/toggleWordWrap.cpp
    codeEditor/browser/toggleWordWrap.h
    codeEditor/browser/quickaccess/gotoLineQuickAccess.cpp
    codeEditor/browser/quickaccess/gotoLineQuickAccess.h
    codeEditor/browser/quickaccess/gotoSymbolQuickAccess.cpp
    codeEditor/browser/quickaccess/gotoSymbolQuickAccess.h
    debug/browser/breakpointEditorContribution.cpp
    debug/browser/breakpointEditorContribution.h
    debug/browser/debug.contribution.cpp
)
target_include_directories(ps_workbench_contrib PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
target_link_libraries(ps_workbench_contrib PUBLIC
    ps_editor_scintilla
    ps_views ps_language_service ps_debug ps_statusbar ps_contributions
    ps_workbench_common ps_commands ps_instantiation ps_foundation ps_configuration
    ps_theme ps_base_browser ps_clipboard ps_working_copy_service
    Qt6::Widgets Qt6::Core)
set_target_properties(ps_workbench_contrib PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
target_compile_features(ps_workbench_contrib PUBLIC cxx_std_17)
