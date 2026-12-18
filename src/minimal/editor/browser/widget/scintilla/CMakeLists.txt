find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

# ps_editor_scintilla —— 内置 Scintilla 文本编辑器（对位 VSCode editor/browser/widget + editor/contrib）。
# 从 src/plotscope/workbench/contrib/scintillaeditor 归位 minimal：只承载 editor 层（editor/browser/widget/scintilla +
# editor/contrib/<feature>/browser）。workbench 层的装配 TU（files/codeEditor/debug）归
# ps_workbench_contrib，反向不成立——editor 层不依赖 workbench 层。
# 只链骨架契约库，不链 ps_minimal 门面——避免编辑器反向依赖装配层；
# 符号由产品入口在最终链接时统一解析。
set(_scintilla_widget_dir ${CMAKE_CURRENT_SOURCE_DIR})
# 编辑器贡献（对位 VSCode editor/contrib/<feature>/browser/<feature>.ts，类名逐字）：
set(_editor_folding_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/folding/browser)
set(_editor_codelens_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codelens/browser)
set(_editor_sticky_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/stickyScroll/browser)
set(_editor_find_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/find/browser)
set(_editor_zonewidget_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/zoneWidget/browser)
set(_editor_peekview_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/peekView/browser)
# 装配件（对位 VSCode editor/browser/widget/codeEditor/codeEditorContributions.ts）：
set(_editor_codeeditor_dir ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/widget/codeEditor)

add_library(ps_editor_scintilla OBJECT
    ${_scintilla_widget_dir}/ScintillaEditorWidget.cpp
    ${_scintilla_widget_dir}/ScintillaEditorWidget.h
    ${_editor_codeeditor_dir}/codeEditorContributions.cpp
    ${_editor_codeeditor_dir}/codeEditorContributions.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/editorExtensions.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/editorExtensions.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/services/codeEditorService.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/services/abstractCodeEditorService.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/services/abstractCodeEditorService.h
    # 面包屑（BreadcrumbsWidget + Picker + Model）归位到 base/browser/ui/breadcrumbs（ps_base_browser）；
    # 基准 base/browser/ui/breadcrumbs/breadcrumbsWidget.ts，此处仅保留 editor 侧装配与取色适配。
    ${_editor_find_dir}/findWidget.cpp
    ${_editor_find_dir}/findWidget.h
    ${_editor_find_dir}/findController.cpp
    ${_editor_find_dir}/findController.h
    ${_editor_find_dir}/findModel.h
    ${_editor_zonewidget_dir}/zoneWidget.cpp
    ${_editor_zonewidget_dir}/zoneWidget.h
    ${_editor_peekview_dir}/peekView.cpp
    ${_editor_peekview_dir}/peekView.h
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
    ${_editor_folding_dir}/foldingCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/linesOperations/browser/linesOperations.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/wordOperations/browser/wordOperations.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/cursorUndo/browser/cursorUndo.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/comment/browser/comment.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/indentation/browser/indentation.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/bracketMatching/browser/bracketMatching.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/wordHighlighter/browser/wordHighlighter.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/fontZoom/browser/fontZoom.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/caretOperations/browser/caretOperations.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/anchorSelect/browser/anchorSelect.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/insertFinalNewLine/browser/insertFinalNewLine.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/toggleTabFocusMode/browser/toggleTabFocusMode.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/wordPartOperations/browser/wordPartOperations.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/unusualLineTerminators/browser/unusualLineTerminators.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/inPlaceReplace/browser/inPlaceReplace.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/common/languages/formatting.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/format/browser/format.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/multicursor/browser/multicursor.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoError/browser/gotoError.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/editorState/browser/editorState.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/links/browser/links.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/linkedEditing/browser/linkedEditing.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/rename/browser/rename.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/parameterHints/browser/parameterHints.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/quickAccess/browser/editorNavigationQuickAccess.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/quickAccess/browser/gotoLineQuickAccess.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/quickAccess/browser/gotoSymbolQuickAccess.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/quickAccess/browser/commandsQuickAccess.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/goToSymbol.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/referencesModel.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/symbolNavigation.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/goToCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/peek/referencesController.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codeAction/common/types.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codeAction/browser/codeAction.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codeAction/browser/codeActionCommands.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/hover/browser/contentHoverComputer.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/hover/browser/hoverActions.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggest.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestMemory.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/wordDistance.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestOvertypingCapturer.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestInlineCompletions.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/link/clickLinkGesture.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/link/goToDefinitionAtPosition.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/rename/browser/renameWidget.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/parameterHints/browser/parameterHintsWidget.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/hover/browser/contentHoverWidget.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codeAction/browser/lightBulbWidget.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/completionModel.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestModel.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestController.cpp
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestAlternatives.cpp
    ${_editor_folding_dir}/folding.h
    ${_editor_folding_dir}/foldingCommands.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/linesOperations/browser/linesOperations.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/wordOperations/browser/wordOperations.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/cursorUndo/browser/cursorUndo.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/comment/browser/comment.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/indentation/browser/indentation.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/common/languages/formatting.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/common/fuzzyScorerLite.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/format/browser/format.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/multicursor/browser/multicursor.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoError/browser/gotoError.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/editorState/browser/editorState.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/links/browser/links.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/linkedEditing/browser/linkedEditing.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/rename/browser/rename.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/parameterHints/browser/parameterHints.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/quickAccess/browser/editorNavigationQuickAccess.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/quickAccess/browser/gotoLineQuickAccess.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/quickAccess/browser/gotoSymbolQuickAccess.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/quickAccess/browser/commandsQuickAccess.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/goToSymbol.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/referencesModel.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/symbolNavigation.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/goToCommands.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/peek/referencesController.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codeAction/common/types.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codeAction/browser/codeAction.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/clipboard/browser/clipboard.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/wordHighlighter/browser/wordHighlighter.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codeAction/browser/codeActionCommands.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/hover/browser/hoverActionIds.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/hover/browser/contentHoverComputer.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggest.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestMemory.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/wordDistance.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestOvertypingCapturer.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestInlineCompletions.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/link/clickLinkGesture.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/gotoSymbol/browser/link/goToDefinitionAtPosition.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/rename/browser/renameWidget.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/parameterHints/browser/parameterHintsWidget.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/hover/browser/contentHoverWidget.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/codeAction/browser/lightBulbWidget.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/completionModel.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestModel.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/contrib/suggest/browser/suggestController.h
    ${CMAKE_SOURCE_DIR}/src/minimal/editor/browser/widget/scintilla/ScintillaEditUtil.h
    ${_editor_codelens_dir}/codelensController.cpp
    ${_editor_codelens_dir}/codelensController.h
    ${_editor_sticky_dir}/stickyScrollController.cpp
    ${_editor_sticky_dir}/stickyScrollController.h
    ${_editor_sticky_dir}/stickyScrollContribution.cpp
)
target_include_directories(ps_editor_scintilla PUBLIC
    ${_scintilla_widget_dir}
    ${CMAKE_SOURCE_DIR}/src/minimal
)
# Scintilla/Lexilla 头只在承载层目标内可见（PRIVATE）：下游目标不再经 PUBLIC include 透传拿到。
target_include_directories(ps_editor_scintilla PRIVATE
    ${CMAKE_SOURCE_DIR}/src/3rdparty/scintilla/include
    ${CMAKE_SOURCE_DIR}/src/3rdparty/scintilla/src
    ${CMAKE_SOURCE_DIR}/src/3rdparty/scintilla/qt/ScintillaEditBase
    ${CMAKE_SOURCE_DIR}/src/3rdparty/lexilla/include
    ${CMAKE_SOURCE_DIR}/src/3rdparty/lexilla/lexlib
)
target_link_libraries(ps_editor_scintilla PUBLIC
    ps_views ps_language_service ps_debug ps_statusbar ps_contributions
    ps_workbench_common ps_commands ps_instantiation ps_foundation ps_configuration
    ps_theme ps_base_browser ps_clipboard ps_working_copy_service
    Qt6::Widgets Qt6::Core)
target_link_libraries(ps_editor_scintilla PRIVATE scintilla::scintilla lexilla::lexilla)
set_target_properties(ps_editor_scintilla PROPERTIES AUTOMOC ON POSITION_INDEPENDENT_CODE ON)
target_compile_features(ps_editor_scintilla PUBLIC cxx_std_17)
