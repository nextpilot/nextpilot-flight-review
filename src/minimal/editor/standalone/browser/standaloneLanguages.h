// 本文件对位 VSCode 1.148.0 src/vs/editor/common/browser/standaloneLanguages.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::browser_standaloneLanguages {

class EncodedTokenizationSupportAdapter;
class TokenizationSupportAdapter;
struct IToken;
struct ILineTokens;
struct IEncodedLineTokens;
struct TokensProviderFactory;
struct TokensProvider;
struct EncodedTokensProvider;
struct CodeActionContext;
struct CodeActionProvider;
struct CodeActionProviderMetadata;

// 对位 browser/standaloneLanguages.ts :34 function register
inline std::any register_() { return {}; }

// 对位 browser/standaloneLanguages.ts :43 function getLanguages
inline std::any getLanguages() { return {}; }

// 对位 browser/standaloneLanguages.ts :49 function getEncodedLanguageId
inline std::any getEncodedLanguageId() { return {}; }

// 对位 browser/standaloneLanguages.ts :57 function score
inline std::any score() { return {}; }

// 对位 browser/standaloneLanguages.ts :65 function onLanguage
inline std::any onLanguage() { return {}; }

// 对位 browser/standaloneLanguages.ts :85 function onLanguageEncountered
inline std::any onLanguageEncountered() { return {}; }

// 对位 browser/standaloneLanguages.ts :103 function setLanguageConfiguration
inline std::any setLanguageConfiguration() { return {}; }

// 对位 browser/standaloneLanguages.ts :115 class EncodedTokenizationSupportAdapter
class EncodedTokenizationSupportAdapter
{
public:
    QString languageId;
    std::any actual;
    std::any languageService;
    std::any standaloneThemeService;
    double startIndex;
    QString scopes;
    std::vector<std::any> tokens;
    std::any endState;
    std::any provideHover;
    std::any providedCodeActionKinds;
    std::any documentation;
    std::function<void()> provideCodeActions;
    std::any resolveCodeAction;
    std::vector<std::any> markers;
    std::optional<QString> only;
    std::any trigger;
    std::any register_;
    std::any getLanguages;
    std::any onLanguage;
    std::any onLanguageEncountered;
    std::any getEncodedLanguageId;
    std::any score;
    std::any setLanguageConfiguration;
    std::any setColorMap;
    std::any registerTokensProviderFactory;
    std::any setTokensProvider;
    std::any setMonarchTokensProvider;
    std::any registerReferenceProvider;
    std::any registerRenameProvider;
    std::any registerNewSymbolNameProvider;
    std::any registerCompletionItemProvider;
    std::any registerSignatureHelpProvider;
    std::any registerHoverProvider;
    std::any registerDocumentSymbolProvider;
    std::any registerDocumentHighlightProvider;
    std::any registerLinkedEditingRangeProvider;
    std::any registerDefinitionProvider;
    std::any registerImplementationProvider;
    std::any registerTypeDefinitionProvider;
    std::any registerCodeLensProvider;
    std::any registerCodeActionProvider;
    std::any registerDocumentFormattingEditProvider;
    std::any registerDocumentRangeFormattingEditProvider;
    std::any registerOnTypeFormattingEditProvider;
    std::any registerLinkProvider;
    std::any registerColorProvider;
    std::any registerFoldingRangeProvider;
    std::any registerDeclarationProvider;
    std::any registerSelectionRangeProvider;
    std::any registerDocumentSemanticTokensProvider;
    std::any registerDocumentRangeSemanticTokensProvider;
    std::any registerInlineCompletionsProvider;
    std::any registerInlayHintsProvider;
    std::any DocumentHighlightKind;
    std::any CompletionItemKind;
    std::any CompletionItemTag;
    std::any CompletionItemInsertTextRule;
    std::any SymbolKind;
    std::any SymbolTag;
    std::any IndentAction;
    std::any CompletionTriggerKind;
    std::any SignatureHelpTriggerKind;
    std::any InlayHintKind;
    std::any InlineCompletionTriggerKind;
    std::any CodeActionTriggerType;
    std::any NewSymbolNameTag;
    std::any NewSymbolNameTriggerKind;
    std::any PartialAcceptTriggerKind;
    std::any HoverVerbosityAction;
    std::any InlineCompletionEndOfLifeReasonKind;
    std::any InlineCompletionHintStyle;
    std::any FoldingRangeKind;
    std::any SelectedSuggestionInfo;
    std::any EditDeltaInfo;
};

// 对位 browser/standaloneLanguages.ts :149 class TokenizationSupportAdapter
class TokenizationSupportAdapter
{
public:
    std::any languageId;
    std::any actual;
    std::any languageService;
    std::any standaloneThemeService;
    double startIndex;
    QString scopes;
    std::vector<std::any> tokens;
    std::any endState;
    std::any provideHover;
    std::any providedCodeActionKinds;
    std::any documentation;
    std::function<void()> provideCodeActions;
    std::any resolveCodeAction;
    std::vector<std::any> markers;
    std::optional<QString> only;
    std::any trigger;
    std::any register_;
    std::any getLanguages;
    std::any onLanguage;
    std::any onLanguageEncountered;
    std::any getEncodedLanguageId;
    std::any score;
    std::any setLanguageConfiguration;
    std::any setColorMap;
    std::any registerTokensProviderFactory;
    std::any setTokensProvider;
    std::any setMonarchTokensProvider;
    std::any registerReferenceProvider;
    std::any registerRenameProvider;
    std::any registerNewSymbolNameProvider;
    std::any registerCompletionItemProvider;
    std::any registerSignatureHelpProvider;
    std::any registerHoverProvider;
    std::any registerDocumentSymbolProvider;
    std::any registerDocumentHighlightProvider;
    std::any registerLinkedEditingRangeProvider;
    std::any registerDefinitionProvider;
    std::any registerImplementationProvider;
    std::any registerTypeDefinitionProvider;
    std::any registerCodeLensProvider;
    std::any registerCodeActionProvider;
    std::any registerDocumentFormattingEditProvider;
    std::any registerDocumentRangeFormattingEditProvider;
    std::any registerOnTypeFormattingEditProvider;
    std::any registerLinkProvider;
    std::any registerColorProvider;
    std::any registerFoldingRangeProvider;
    std::any registerDeclarationProvider;
    std::any registerSelectionRangeProvider;
    std::any registerDocumentSemanticTokensProvider;
    std::any registerDocumentRangeSemanticTokensProvider;
    std::any registerInlineCompletionsProvider;
    std::any registerInlayHintsProvider;
    std::any DocumentHighlightKind;
    std::any CompletionItemKind;
    std::any CompletionItemTag;
    std::any CompletionItemInsertTextRule;
    std::any SymbolKind;
    std::any SymbolTag;
    std::any IndentAction;
    std::any CompletionTriggerKind;
    std::any SignatureHelpTriggerKind;
    std::any InlayHintKind;
    std::any InlineCompletionTriggerKind;
    std::any CodeActionTriggerType;
    std::any NewSymbolNameTag;
    std::any NewSymbolNameTriggerKind;
    std::any PartialAcceptTriggerKind;
    std::any HoverVerbosityAction;
    std::any InlineCompletionEndOfLifeReasonKind;
    std::any InlineCompletionHintStyle;
    std::any FoldingRangeKind;
    std::any SelectedSuggestionInfo;
    std::any EditDeltaInfo;
};

// 对位 browser/standaloneLanguages.ts :267 interface IToken
struct IToken
{
    double startIndex;
    QString scopes;
};

// 对位 browser/standaloneLanguages.ts :275 interface ILineTokens
struct ILineTokens
{
    std::vector<std::any> tokens;
    std::any endState;
};

// 对位 browser/standaloneLanguages.ts :290 interface IEncodedLineTokens
struct IEncodedLineTokens
{
    std::any tokens;
    std::any endState;
};

// 对位 browser/standaloneLanguages.ts :322 interface TokensProviderFactory
struct TokensProviderFactory
{
};

// 对位 browser/standaloneLanguages.ts :329 interface TokensProvider
struct TokensProvider
{
};

// 对位 browser/standaloneLanguages.ts :343 interface EncodedTokensProvider
struct EncodedTokensProvider
{
};

// 对位 browser/standaloneLanguages.ts :374 function setColorMap
inline std::any setColorMap() { return {}; }

// 对位 browser/standaloneLanguages.ts :408 function registerTokensProviderFactory
inline std::any registerTokensProviderFactory() { return {}; }

// 对位 browser/standaloneLanguages.ts :428 function setTokensProvider
inline std::any setTokensProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :445 function setMonarchTokensProvider
inline std::any setMonarchTokensProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :458 function registerReferenceProvider
inline std::any registerReferenceProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :466 function registerRenameProvider
inline std::any registerRenameProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :474 function registerNewSymbolNameProvider
inline std::any registerNewSymbolNameProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :482 function registerSignatureHelpProvider
inline std::any registerSignatureHelpProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :490 function registerHoverProvider
inline std::any registerHoverProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :515 function registerDocumentSymbolProvider
inline std::any registerDocumentSymbolProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :523 function registerDocumentHighlightProvider
inline std::any registerDocumentHighlightProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :531 function registerLinkedEditingRangeProvider
inline std::any registerLinkedEditingRangeProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :539 function registerDefinitionProvider
inline std::any registerDefinitionProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :547 function registerImplementationProvider
inline std::any registerImplementationProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :555 function registerTypeDefinitionProvider
inline std::any registerTypeDefinitionProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :563 function registerCodeLensProvider
inline std::any registerCodeLensProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :571 function registerCodeActionProvider
inline std::any registerCodeActionProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :590 function registerDocumentFormattingEditProvider
inline std::any registerDocumentFormattingEditProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :598 function registerDocumentRangeFormattingEditProvider
inline std::any registerDocumentRangeFormattingEditProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :606 function registerOnTypeFormattingEditProvider
inline std::any registerOnTypeFormattingEditProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :614 function registerLinkProvider
inline std::any registerLinkProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :622 function registerCompletionItemProvider
inline std::any registerCompletionItemProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :630 function registerColorProvider
inline std::any registerColorProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :638 function registerFoldingRangeProvider
inline std::any registerFoldingRangeProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :646 function registerDeclarationProvider
inline std::any registerDeclarationProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :654 function registerSelectionRangeProvider
inline std::any registerSelectionRangeProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :666 function registerDocumentSemanticTokensProvider
inline std::any registerDocumentSemanticTokensProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :678 function registerDocumentRangeSemanticTokensProvider
inline std::any registerDocumentRangeSemanticTokensProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :686 function registerInlineCompletionsProvider
inline std::any registerInlineCompletionsProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :694 function registerInlayHintsProvider
inline std::any registerInlayHintsProvider() { return {}; }

// 对位 browser/standaloneLanguages.ts :703 interface CodeActionContext
struct CodeActionContext
{
    std::vector<std::any> markers;
    std::optional<QString> only;
    std::any trigger;
};

// 对位 browser/standaloneLanguages.ts :725 interface CodeActionProvider
struct CodeActionProvider
{
};

// 对位 browser/standaloneLanguages.ts :742 interface CodeActionProviderMetadata
struct CodeActionProviderMetadata
{
    std::optional<std::vector<QString>> providedCodeActionKinds;
    std::optional<std::vector<std::any>> documentation;
};

// 对位 browser/standaloneLanguages.ts :759 function createMonacoLanguagesAPI
inline std::any createMonacoLanguagesAPI() { return {}; }

} // namespace nextpilot::plotscope::editor::browser_standaloneLanguages
