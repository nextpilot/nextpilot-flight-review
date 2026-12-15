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
    # 文档符号契约与大纲模型（对位 languages.ts 的 DocumentSymbolProvider +
    # editor/contrib/documentSymbols/browser/outlineModel.ts）。内置 provider 在同一库内
    # 显式注册，避免 STATIC 库的静态自注册 TU 被链接器裁剪。
    ../contrib/documentSymbols/browser/outlineModel.cpp
    ../contrib/documentSymbols/browser/outlineModel.h
    ../contrib/documentSymbols/browser/documentSymbols.h
    # Code Lens 纯逻辑契约 + 本仓内置 provider（对位 languages.ts CodeLensProvider +
    # codelens.ts getCodeLensModel；数据源真实，来自文档符号）。
    codeLensModel.cpp
    codeLensModel.h
    symbols/BuiltinCodeLensProvider.cpp
    symbols/BuiltinCodeLensProvider.h
    symbols/LineSymbolScanner.cpp
    symbols/LineSymbolScanner.h
    symbols/BuiltinDocumentSymbolProviders.cpp
    symbols/BuiltinDocumentSymbolProviders.h
)
target_include_directories(ps_language_service PUBLIC ${CMAKE_SOURCE_DIR}/src/minimal)
# ILanguageContribution 来自 ps_contributions；IConfigurationService 契约头来自 ps_configuration。
target_link_libraries(ps_language_service PUBLIC
    ps_contributions ps_instantiation ps_foundation ps_configuration Qt6::Core)
target_compile_features(ps_language_service PUBLIC cxx_std_17)
set_target_properties(ps_language_service PROPERTIES AUTOMOC OFF)
