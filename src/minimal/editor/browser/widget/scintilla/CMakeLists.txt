find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# ps_editor_scintilla —— 内置 Scintilla 文本编辑器（对位 VSCode editor/browser/widget + editor/contrib）。
# 从 src/contrib/scintillaeditor 归位 minimal：Scintilla 控件核心落 editor/browser/widget/scintilla；
# 文本编辑器本体与 files 贡献落 workbench/contrib/files（对位基准 textFileEditor.ts / files.contribution.ts），
# 二者同编进本 target（自注册 TU 需与测试/产品显式链接的同一 target 承载，目录落点仍按基准）。
# 层号 L3（见 tools/ci/architecture_contract.py LAYER_EXACT）：只链 L0-L3 的契约库，
# 不再链 ps_minimal(L5) 门面——避免 L3→L5 倒挂；符号由产品入口在最终链接时统一解析。
set(_scintilla_widget_dir ${CMAKE_CURRENT_SOURCE_DIR})
# 编辑器贡献（对位 VSCode editor/contrib/<feature>/browser/<feature>.ts，类名逐字）：
set(_editor_folding_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/folding/browser)
set(_editor_codelens_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codelens/browser)
set(_editor_sticky_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/stickyScroll/browser)
set(_editor_find_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/find/browser)
set(_editor_zonewidget_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/zoneWidget/browser)
# 装配件（对位 VSCode editor/browser/widget/codeEditor/codeEditorContributions.ts）：
set(_editor_codeeditor_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/widget/codeEditor)
# 断点编辑器贡献归 workbench/debug（对位 VSCode workbench/contrib/debug/browser/）：
set(_debug_browser_dir ${CMAKE_SOURCE_DIR}/src/minimal/workbench/contrib/debug/browser)

add_library(ps_editor_scintilla OBJECT
    ${_scintilla_widget_dir}/ScintillaEditorWidget.cpp
    ${_scintilla_widget_dir}/ScintillaEditorWidget.h
    ${_editor_codeeditor_dir}/codeEditorContributions.cpp
    ${_editor_codeeditor_dir}/codeEditorContributions.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/editorExtensions.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/editorExtensions.h
    # 面包屑（BreadcrumbsWidget + Picker + Model）归位到 base/browser/ui/breadcrumbs（ps_base_browser）；
    # 基准 base/browser/ui/breadcrumbs/breadcrumbsWidget.ts，此处仅保留 editor 侧装配与取色适配。
    ${_editor_find_dir}/findWidget.cpp
    ${_editor_find_dir}/findWidget.h
    ${_editor_find_dir}/findController.cpp
    ${_editor_find_dir}/findController.h
    # 内置文本编辑器本体与 files 贡献（对位 textFileEditor.ts / files.contribution.ts）：
    # 目录落点按基准在 workbench/contrib/files，但自注册 TU 必须与本 target 同链接面，
    # 故源随本 target 编译（target 边界≠层边界，同 breakpointEditorContribution 先例）。
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/contrib/files/browser/editors/textFileEditor.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/contrib/files/browser/editors/textFileEditor.h
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/contrib/files/browser/files.contribution.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/contrib/codeEditor/browser/toggleWordWrap.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/workbench/contrib/codeEditor/browser/toggleWordWrap.h
    ${_editor_zonewidget_dir}/zoneWidget.cpp
    ${_editor_zonewidget_dir}/zoneWidget.h
    ${_scintilla_widget_dir}/ScintillaMinimap.cpp
    ${_scintilla_widget_dir}/ScintillaMinimap.h
    ${_editor_sticky_dir}/stickyScrollWidget.cpp
    ${_editor_sticky_dir}/stickyScrollWidget.h
    ${_scintilla_widget_dir}/ScintillaLexerFactory.cpp
    ${_scintilla_widget_dir}/ScintillaLexerFactory.h
    ${_scintilla_widget_dir}/ScintillaTextModel.cpp
    ${_scintilla_widget_dir}/ScintillaTextModel.h
    ${_scintilla_widget_dir}/ScintillaViewModel.cpp
    ${_scintilla_widget_dir}/ScintillaViewModel.h
    ${_editor_folding_dir}/folding.cpp
    ${_editor_folding_dir}/folding.h
    ${_editor_codelens_dir}/codelensController.cpp
    ${_editor_codelens_dir}/codelensController.h
    ${_editor_sticky_dir}/stickyScrollController.cpp
    ${_editor_sticky_dir}/stickyScrollController.h
    ${_editor_sticky_dir}/stickyScrollContribution.cpp
    ${_debug_browser_dir}/breakpointEditorContribution.cpp
    ${_debug_browser_dir}/breakpointEditorContribution.h
    ${_debug_browser_dir}/debug.contribution.cpp
)
target_include_directories(ps_editor_scintilla PUBLIC
    ${_scintilla_widget_dir}
    ${CMAKE_SOURCE_DIR}/src/minimal
)
target_link_libraries(ps_editor_scintilla PUBLIC
    ps_views ps_language_service ps_debug ps_statusbar ps_contributions
    ps_workbench_common ps_commands ps_instantiation ps_foundation ps_configuration
    ps_theme ps_base_browser ps_clipboard ps_working_copy_service
    scintilla::scintilla lexilla::lexilla Qt6::Widgets Qt6::Core)
set_target_properties(ps_editor_scintilla PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
target_compile_features(ps_editor_scintilla PUBLIC cxx_std_17)
