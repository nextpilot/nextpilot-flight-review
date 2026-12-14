find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# ps_editor_scintilla —— 内置 Scintilla 文本编辑器（对位 VSCode editor/widget + workbench contrib/codeEditor）。
# 从 src/contrib/scintillaeditor 归位 minimal：控件核心（widget）与贡献注册（contrib）分处两目录、
# 共用同一 target。分层版对位 VSCode 的 editor/browser/widget + workbench/contrib/codeEditor 布局。
# 层号 L3（见 tools/ci/architecture_contract.py LAYER_EXACT）：只链 L0-L3 的契约库，
# 不再链 ps_minimal(L5) 门面——避免 L3→L5 倒挂；符号由产品入口在最终链接时统一解析。
set(_scintilla_widget_dir ${CMAKE_CURRENT_SOURCE_DIR})
set(_scintilla_contrib_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../contrib/scintilla)

add_library(ps_editor_scintilla OBJECT
    ${_scintilla_widget_dir}/ScintillaEditorWidget.cpp
    ${_scintilla_widget_dir}/ScintillaEditorWidget.h
    ${_scintilla_widget_dir}/BreadcrumbsWidget.cpp
    ${_scintilla_widget_dir}/BreadcrumbsWidget.h
    ${_scintilla_widget_dir}/BreadcrumbsPickerWidget.cpp
    ${_scintilla_widget_dir}/BreadcrumbsPickerWidget.h
    ${_scintilla_widget_dir}/ScintillaFindWidget.cpp
    ${_scintilla_widget_dir}/ScintillaFindWidget.h
    ${_scintilla_widget_dir}/ScintillaMinimap.cpp
    ${_scintilla_widget_dir}/ScintillaMinimap.h
    ${_scintilla_widget_dir}/StickyScrollWidget.cpp
    ${_scintilla_widget_dir}/StickyScrollWidget.h
    ${_scintilla_widget_dir}/ScintillaLexerFactory.cpp
    ${_scintilla_widget_dir}/ScintillaLexerFactory.h
    ${_scintilla_widget_dir}/ScintillaTextModel.cpp
    ${_scintilla_widget_dir}/ScintillaTextModel.h
    ${_scintilla_widget_dir}/ScintillaViewModel.cpp
    ${_scintilla_widget_dir}/ScintillaViewModel.h
    ${_scintilla_contrib_dir}/ScintillaEditorProvider.cpp
    ${_scintilla_contrib_dir}/ScintillaEditorProvider.h
    ${_scintilla_contrib_dir}/ScintillaEditorContribution.cpp
    ${_scintilla_contrib_dir}/ScintillaEditorContribution.h
)
target_include_directories(ps_editor_scintilla PUBLIC
    ${_scintilla_widget_dir}
    ${_scintilla_contrib_dir}
    ${CMAKE_SOURCE_DIR}/src/minimal
)
target_link_libraries(ps_editor_scintilla PUBLIC
    ps_views ps_language_service ps_debug ps_statusbar ps_contributions
    ps_workbench_common ps_commands ps_instantiation ps_foundation ps_configuration
    ps_theme ps_base_browser ps_clipboard ps_working_copy_service
    scintilla::scintilla lexilla::lexilla Qt6::Widgets Qt6::Core)
set_target_properties(ps_editor_scintilla PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
target_compile_features(ps_editor_scintilla PUBLIC cxx_std_17)
