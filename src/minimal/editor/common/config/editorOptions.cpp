// 对位 VSCode 1.148.0 editor/common/config/editorOptions.ts —— 编译单元入口。
// 契约全部在 editorOptions.h（机械对位生成），此处纳入构建做真实编译校验。
#include "editor/common/config/editorOptions.h"

// editor/common root 组对位头纳入编译校验（机械搬运批次）。
#include "editor/common/coordinatesConverter.h"
#include "editor/common/editorAction.h"
#include "editor/common/editorContextKeys.h"
#include "editor/common/editorFeatures.h"
#include "editor/common/editorTheme.h"
#include "editor/common/encodedTokenAttributes.h"
#include "editor/common/inputMode.h"
#include "editor/common/languageFeatureRegistry.h"
#include "editor/common/languageSelector.h"
#include "editor/common/modelLineProjectionData.h"
#include "editor/common/multiDiffEditor.h"
#include "editor/common/standaloneStrings.h"
#include "editor/common/textModelBracketPairs.h"
#include "editor/common/textModelEditSource.h"
#include "editor/common/textModelEvents.h"
#include "editor/common/textModelGuides.h"
#include "editor/common/tokenizationRegistry.h"
#include "editor/common/tokenizationTextModelPart.h"
#include "editor/common/viewEventHandler.h"
#include "editor/common/viewEvents.h"
#include "editor/common/viewModelEventDispatcher.h"

// editor/common/languages 组对位头纳入编译校验。
#include "editor/common/languages/autoIndent.h"
#include "editor/common/languages/defaultDocumentColorsComputer.h"
#include "editor/common/languages/enterAction.h"
#include "editor/common/languages/language.h"
#include "editor/common/languages/languageConfiguration.h"
#include "editor/common/languages/languageConfigurationRegistry.h"
#include "editor/common/languages/linkComputer.h"
#include "editor/common/languages/modesRegistry.h"
#include "editor/common/languages/nullTokenize.h"
#include "editor/common/languages/supports.h"
#include "editor/common/languages/textToHtmlTokenizer.h"
#include "editor/common/languages/supports/characterPair.h"
#include "editor/common/languages/supports/electricCharacter.h"
#include "editor/common/languages/supports/indentRules.h"
#include "editor/common/languages/supports/indentationLineProcessor.h"
#include "editor/common/languages/supports/inplaceReplaceSupport.h"
#include "editor/common/languages/supports/languageBracketsConfiguration.h"
#include "editor/common/languages/supports/onEnter.h"
#include "editor/common/languages/supports/richEditBrackets.h"

// editor/common/cursor 组对位头纳入编译校验。
#include "editor/common/cursor/cursor.h"
#include "editor/common/cursor/cursorAtomicMoveOperations.h"
#include "editor/common/cursor/cursorCollection.h"
#include "editor/common/cursor/cursorColumnSelection.h"
#include "editor/common/cursor/cursorContext.h"
#include "editor/common/cursor/cursorDeleteOperations.h"
#include "editor/common/cursor/cursorMoveOperations.h"
#include "editor/common/cursor/cursorTypeEditOperations.h"
#include "editor/common/cursor/cursorTypeOperations.h"
#include "editor/common/cursor/cursorWordOperations.h"
#include "editor/common/cursor/oneCursor.h"

// editor/common/diff 组对位头纳入编译校验。
#include "editor/common/diff/defaultLinesDiffComputer/algorithms/diffAlgorithm.h"
#include "editor/common/diff/defaultLinesDiffComputer/algorithms/dynamicProgrammingDiffing.h"
#include "editor/common/diff/defaultLinesDiffComputer/algorithms/myersDiffAlgorithm.h"
#include "editor/common/diff/defaultLinesDiffComputer/computeMovedLines.h"
#include "editor/common/diff/defaultLinesDiffComputer/defaultLinesDiffComputer.h"
#include "editor/common/diff/defaultLinesDiffComputer/heuristicSequenceOptimizations.h"
#include "editor/common/diff/defaultLinesDiffComputer/lineSequence.h"
#include "editor/common/diff/defaultLinesDiffComputer/linesSliceCharSequence.h"
#include "editor/common/diff/defaultLinesDiffComputer/utils.h"
#include "editor/common/diff/documentDiffProvider.h"
#include "editor/common/diff/externalLinesDiffComputer.h"
#include "editor/common/diff/legacyLinesDiffComputer.h"
#include "editor/common/diff/linesDiffComputer.h"
#include "editor/common/diff/linesDiffComputers.h"
#include "editor/common/diff/linesDiffWithFallback.h"
#include "editor/common/diff/rangeMapping.h"
#include "editor/common/diff/verifyLinesDiff.h"

// editor/common/model 组对位头纳入编译校验。
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsImpl.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/ast.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/beforeEditPositionMapper.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/bracketPairsTree.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/brackets.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/combineTextEditInfos.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/concat23Trees.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/length.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/nodeReader.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/parser.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/smallImmutableSet.h"
#include "editor/common/model/bracketPairsTextModelPart/bracketPairsTree/tokenizer.h"
#include "editor/common/model/bracketPairsTextModelPart/colorizedBracketPairsDecorationProvider.h"
#include "editor/common/model/bracketPairsTextModelPart/fixBrackets.h"
#include "editor/common/model/decorationProvider.h"
#include "editor/common/model/editStack.h"
#include "editor/common/model/fixedArray.h"
#include "editor/common/model/guidesTextModelPart.h"
#include "editor/common/model/indentationGuesser.h"
#include "editor/common/model/intervalTree.h"
#include "editor/common/model/mirrorTextModel.h"
#include "editor/common/model/pieceTreeTextBuffer/pieceTreeBase.h"
#include "editor/common/model/pieceTreeTextBuffer/pieceTreeTextBuffer.h"
#include "editor/common/model/pieceTreeTextBuffer/pieceTreeTextBufferBuilder.h"
#include "editor/common/model/pieceTreeTextBuffer/rbTreeBase.h"
#include "editor/common/model/prefixSumComputer.h"
#include "editor/common/model/textModel.h"
#include "editor/common/model/textModelPart.h"
#include "editor/common/model/textModelSearch.h"
#include "editor/common/model/textModelStringEdit.h"
#include "editor/common/model/textModelText.h"
#include "editor/common/model/textModelTokens.h"
#include "editor/common/model/tokens/abstractSyntaxTokenBackend.h"
#include "editor/common/model/tokens/annotations.h"
#include "editor/common/model/tokens/tokenizationFontDecorationsProvider.h"
#include "editor/common/model/tokens/tokenizationTextModelPart.h"
#include "editor/common/model/tokens/tokenizerSyntaxTokenBackend.h"
#include "editor/common/model/tokens/treeSitter/cursorUtils.h"
#include "editor/common/model/tokens/treeSitter/tokenStore.h"
#include "editor/common/model/tokens/treeSitter/treeSitterSyntaxTokenBackend.h"
#include "editor/common/model/tokens/treeSitter/treeSitterTokenizationImpl.h"
#include "editor/common/model/tokens/treeSitter/treeSitterTree.h"
#include "editor/common/model/utils.h"

// editor/common/services 组对位头纳入编译校验。
#include "editor/common/services/completionsEnablement.h"
#include "editor/common/services/editorBaseApi.h"
#include "editor/common/services/editorWebWorker.h"
#include "editor/common/services/editorWebWorkerMain.h"
#include "editor/common/services/editorWorker.h"
#include "editor/common/services/editorWorkerHost.h"
#include "editor/common/services/findSectionHeaders.h"
#include "editor/common/services/getIconClasses.h"
#include "editor/common/services/inMemoryTextModelService.h"
#include "editor/common/services/languageFeatureDebounce.h"
#include "editor/common/services/languageFeatures.h"
#include "editor/common/services/languageFeaturesService.h"
#include "editor/common/services/languageService.h"
#include "editor/common/services/languagesAssociations.h"
#include "editor/common/services/languagesRegistry.h"
#include "editor/common/services/markerDecorations.h"
#include "editor/common/services/markerDecorationsService.h"
#include "editor/common/services/model.h"
#include "editor/common/services/modelService.h"
#include "editor/common/services/modelUndoRedoParticipant.h"
#include "editor/common/services/resolverService.h"
#include "editor/common/services/semanticTokensDto.h"
#include "editor/common/services/semanticTokensProviderStyling.h"
#include "editor/common/services/semanticTokensStyling.h"
#include "editor/common/services/semanticTokensStylingService.h"
#include "editor/common/services/textModelSync/textModelSync.impl.h"
#include "editor/common/services/textModelSync/textModelSync.protocol.h"
#include "editor/common/services/textResourceConfiguration.h"
#include "editor/common/services/textResourceConfigurationService.h"
#include "editor/common/services/treeSitter/treeSitterLibraryService.h"
#include "editor/common/services/treeSitter/treeSitterThemeService.h"
#include "editor/common/services/treeViewsDnd.h"
#include "editor/common/services/treeViewsDndService.h"
#include "editor/common/services/unicodeTextModelHighlighter.h"

// editor/common viewLayout/viewModel/tokens/standalone 组对位头纳入编译校验。
#include "editor/common/viewLayout/lineDecorations.h"
#include "editor/common/viewLayout/lineHeights.h"
#include "editor/common/viewLayout/linePart.h"
#include "editor/common/viewLayout/linesLayout.h"
#include "editor/common/viewLayout/viewLayout.h"
#include "editor/common/viewLayout/viewLineRenderer.h"
#include "editor/common/viewLayout/viewLinesViewportData.h"
#include "editor/common/viewModel/glyphLanesModel.h"
#include "editor/common/viewModel/inlineDecorations.h"
#include "editor/common/viewModel/minimapTokensColorTracker.h"
#include "editor/common/viewModel/modelLineProjection.h"
#include "editor/common/viewModel/monospaceLineBreaksComputer.h"
#include "editor/common/viewModel/overviewZoneManager.h"
#include "editor/common/viewModel/screenReaderSimpleModel.h"
#include "editor/common/viewModel/viewContext.h"
#include "editor/common/viewModel/viewModelDecoration.h"
#include "editor/common/viewModel/viewModelDecorations.h"
#include "editor/common/viewModel/viewModelImpl.h"
#include "editor/common/viewModel/viewModelLines.h"
#include "editor/common/tokens/common.h"
#include "editor/common/tokens/contiguousMultilineTokens.h"
#include "editor/common/tokens/contiguousMultilineTokensBuilder.h"
#include "editor/common/tokens/contiguousTokensEditing.h"
#include "editor/common/tokens/contiguousTokensStore.h"
#include "editor/common/tokens/lineTokens.h"
#include "editor/common/tokens/sparseMultilineTokens.h"
#include "editor/common/tokens/sparseTokensStore.h"
#include "editor/common/tokens/tokenWithTextArray.h"
#include "editor/common/standalone/standaloneEnums.h"

// ---- EditorRenderLineNumbersOption（对位 editorOptions.ts:4027）----

namespace nextpilot::plotscope::editor::config {

const QStringList &EditorRenderLineNumbersOption::enumValues()
{
    // 对位 ctor 第四参 schema `enum: ['off', 'on', 'relative', 'interval']`（:4034）。
    static const QStringList values{QStringLiteral("off"), QStringLiteral("on"), QStringLiteral("relative"),
                                    QStringLiteral("interval")};
    return values;
}

std::any EditorRenderLineNumbersOption::defaultValue() const
{
    // 对位 :4031 `super(..., { renderType: RenderLineNumbersType.On, renderFn: null }, ...)`。
    return std::any(InternalEditorRenderLineNumbersOptions{});
}

InternalEditorRenderLineNumbersOptions EditorRenderLineNumbersOption::validate(const LineNumbersType &lineNumbers)
{
    // 基准此处读 this.defaultValue（字段）；C++ 由虚函数覆盖承载，取默认实例的装箱结果。
    const InternalEditorRenderLineNumbersOptions fallback =
        std::any_cast<InternalEditorRenderLineNumbersOptions>(EditorRenderLineNumbersOption().defaultValue());
    if (!lineNumbers.has_value())
        return fallback;

    InternalEditorRenderLineNumbersOptions result = fallback;
    if (lineNumbers.type() == typeid(std::function<QString(int)>))
    {
        // :4052-4054 typeof lineNumbers === 'function' → Custom + renderFn。
        result.renderType = RenderLineNumbersType::Custom;
        result.renderFn = std::any_cast<std::function<QString(int)>>(lineNumbers);
        return result;
    }
    const QString value = std::any_cast<QString>(lineNumbers);
    if (value == QLatin1String("interval"))
        result.renderType = RenderLineNumbersType::Interval;
    else if (value == QLatin1String("relative"))
        result.renderType = RenderLineNumbersType::Relative;
    else if (value == QLatin1String("on"))
        result.renderType = RenderLineNumbersType::On;
    else
        result.renderType = RenderLineNumbersType::Off;
    return result;
}

} // namespace nextpilot::plotscope::editor::config
