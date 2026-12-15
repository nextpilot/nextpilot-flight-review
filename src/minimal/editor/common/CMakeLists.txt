# ps_language_service —— ILanguageService 最小面
# （对位基准 `vs/workbench/services/language/common/languageService.ts` 的
#  WorkbenchLanguageService + `vs/editor/common/services/languageService.ts`）。
#
# 只覆盖三件事：contributes.languages 注册、路径/首行 → languageId、
# files.associations 用户关联覆盖。不引入 LSP / tokenization / diagnostics。
# 服务在 workbench.common.main.cpp 注册（Eager，对位基准 InstantiationType.Eager）。
add_library(ps_language_service STATIC
    services/languageService.cpp
    services/languageService.h
    # 文档符号契约（对位基准 editor/common/languages.ts）：只放 SymbolKind / DocumentSymbol /
    # DocumentSymbolProvider 契约与 SymbolKinds.toLocalizedString 文案。
    languages.cpp
    languages.h
    # 文档符号注册表 + 大纲模型（对位 editor/contrib/documentSymbols/browser/ 的
    # documentSymbols.ts 与 outlineModel.ts）。注册表属贡献侧，不放 common，避免 common 反向依赖 browser。
    ../contrib/documentSymbols/browser/documentSymbols.cpp
    ../contrib/documentSymbols/browser/documentSymbols.h
    ../contrib/documentSymbols/browser/outlineModel.cpp
    ../contrib/documentSymbols/browser/outlineModel.h
    # Code Lens 纯逻辑契约 + 本仓内置 provider（对位 languages.ts CodeLensProvider +
    # codelens.ts getCodeLensModel；数据源真实，来自文档符号）。
    # A15: codeLensModel 归位为 editor/contrib/codelens/browser/codelens（对位基准同名 codelens.ts）。
    ../contrib/codelens/browser/codelens.cpp
    ../contrib/codelens/browser/codelens.h
    # 颜色登记（对位基准 editor/common/core/editorColorRegistry.ts）：编辑器特有 ColorId
    # 的注册面，走 ps_theme 的 colorUtils。cpp 载体差异见 editorColorRegistry.cpp 头部。
    core/editorColorRegistry.cpp
    core/editorColorRegistry.h
    # provider / 扫描器归位 contrib 对位目录（其他 AI 的 A6b 归位）。
    ../contrib/codelens/browser/BuiltinCodeLensProvider.cpp
    ../contrib/codelens/browser/BuiltinCodeLensProvider.h
    ../contrib/documentSymbols/browser/LineSymbolScanner.cpp
    ../contrib/documentSymbols/browser/LineSymbolScanner.h
    ../contrib/documentSymbols/browser/BuiltinDocumentSymbolProviders.cpp
    ../contrib/documentSymbols/browser/BuiltinDocumentSymbolProviders.h
)
target_include_directories(ps_language_service PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
# ILanguageContribution 来自 ps_contributions；IConfigurationService 契约头来自 ps_configuration。
# editorColorRegistry 走 ps_theme 的 colorUtils（registerColor/getColorRegistry）。
target_link_libraries(ps_language_service PUBLIC
    ps_contributions ps_instantiation ps_foundation ps_configuration ps_theme Qt6::Core)
target_compile_features(ps_language_service PUBLIC cxx_std_17)
set_target_properties(ps_language_service PROPERTIES AUTOMOC OFF)
