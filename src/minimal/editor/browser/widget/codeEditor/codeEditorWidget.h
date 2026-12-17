// 本文件对位 VSCode 1.148.0 src/vs/editor/browser/widget/codeEditor/codeEditorWidget.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::widget_codeEditor_codeEditorWidget {

// 对位 widget/codeEditor/codeEditorWidget.ts :2148 const enum BooleanEventValue
enum class BooleanEventValue
{
    NotSet = 0,
    False = 1,
    True = 2,
};

class CodeEditorWidget;
struct ICodeEditorWidgetOptions;
class ModelData;
class BooleanEventEmitter;
template <typename T> class InteractionEmitter;
class EditorContextKeysManager;
class EditorModeContext;
class EditorDecorationsCollection;

// 对位 widget/codeEditor/codeEditorWidget.ts :69 class CodeEditorWidget
class CodeEditorWidget
{
public:
    std::any description;
    std::any className;
    std::any contributions;
    std::any onDidDispose;
    std::any onDidChangeModelContent;
    std::any onDidChangeModelLanguage;
    std::any onDidChangeModelLanguageConfiguration;
    std::any onDidChangeModelOptions;
    std::any onDidChangeModelDecorations;
    std::any onDidChangeLineHeight;
    std::any onDidChangeFont;
    std::any onDidChangeModelTokens;
    std::any onDidChangeConfiguration;
    std::any onWillChangeModel;
    std::any onDidChangeModel;
    std::any onDidChangeCursorPosition;
    std::any onDidChangeCursorSelection;
    std::any onDidAttemptReadOnlyEdit;
    std::any onDidLayoutChange;
    std::any editorTextFocus;
    std::any onDidFocusEditorText;
    std::any onDidBlurEditorText;
    std::any editorWidgetFocus;
    std::any onDidFocusEditorWidget;
    std::any onDidBlurEditorWidget;
    std::any onWillType;
    std::any onDidType;
    std::any onDidCompositionStart;
    std::any onDidCompositionEnd;
    std::any onDidPaste;
    std::any onWillCopy;
    std::any onWillCut;
    std::any onWillPaste;
    std::any onMouseUp;
    std::any onMouseDown;
    std::any onMouseDrag;
    std::any onMouseDrop;
    std::any onMouseDropCanceled;
    std::any onContextMenu;
    std::any onMouseMove;
    std::any onMouseLeave;
    std::any onMouseWheel;
    std::any onKeyUp;
    std::any onKeyDown;
    std::any onDidContentSizeChange;
    std::any onDidScrollChange;
    std::any onDidChangeViewZones;
    std::any onDidChangeHiddenAreas;
    std::any onWillTriggerEditorOperationEvent;
    std::any onBeginUpdate;
    std::any onEndUpdate;
    std::optional<std::any> telemetryData;
    std::any domElement;
    std::any overflowWidgetsDomNode;
    double id;
    std::any configuration;
    std::any contributionsDisposable;
    std::any modelData;
    std::any instantiationService;
    std::any contextKeyService;
    std::any notificationService;
    std::any codeEditorService;
    std::any commandService;
    std::any themeService;
    std::any userInteractionService;
    std::any contentWidgets;
    std::any overlayWidgets;
    std::any glyphMarginWidgets;
    std::any decorationTypeKeysToIds;
    std::any decorationTypeSubtypes;
    std::any bannerDomNode;
    std::any dropIntoEditorDecorations;
    std::any inComposition;
    std::any options;
    std::any codeEditorWidgetOptions;
    std::any onDragOver;
    std::any onDrop;
    std::function<void()> onDragLeave;
    std::function<void()> onDragEnd;
    std::any oldModelUrl;
    std::any newModelUrl;
    std::any lineNumber;
    std::any column;
    std::any selectionStartLineNumber;
    std::any selectionStartColumn;
    std::any positionLineNumber;
    std::any positionColumn;
    std::any scrollLeft;
    std::any scrollTop;
    std::any cursorState;
    std::any viewState;
    std::any contributionsState;
    std::any range;
    std::any languageId;
    std::any widget;
    std::any position;
    std::any top;
    std::any left;
    std::function<void()> batchChanges;
    std::any label;
    std::function<void()> run;
    std::any query;
    std::any secondaryPositions;
    std::any reason;
    std::any source;
    std::any selection;
    std::any secondarySelections;
    std::any modelVersionId;
    std::any oldSelections;
    std::any oldModelVersionId;
    std::function<void()> paste;
    std::function<void()> type;
    std::function<void()> compositionType;
    std::function<void()> startComposition;
    std::function<void()> endComposition;
    std::function<void()> cut;
    std::optional<bool> isSimpleWidget;
    std::optional<std::any> contextMenuId;
    std::optional<std::map<QString, std::any>> contextKeyValues;
    std::any model;
    std::any viewModel;
    std::any view;
    std::any hasRealView;
    std::any listenersToRemove;
    std::any attachedView;
    std::any onDidChangeToTrue;
    std::any onDidChangeToFalse;
    std::any value;
    std::any emitterOptions;
    std::any deliveryQueue;
    std::any editor;
    std::any editorSimpleInput;
    std::any editorFocus;
    std::any textInputFocus;
    std::any tabMovesFocus;
    std::any editorReadonly;
    std::any inDiffEditor;
    std::any editorColumnSelection;
    std::any hasMultipleSelections;
    std::any hasNonEmptySelection;
    std::any canUndo;
    std::any canRedo;
    std::any langId;
    std::any hasCompletionItemProvider;
    std::any hasCodeActionsProvider;
    std::any hasCodeLensProvider;
    std::any hasDefinitionProvider;
    std::any hasDeclarationProvider;
    std::any hasImplementationProvider;
    std::any hasTypeDefinitionProvider;
    std::any hasHoverProvider;
    std::any hasDocumentHighlightProvider;
    std::any hasDocumentSymbolProvider;
    std::any hasReferenceProvider;
    std::any hasRenameProvider;
    std::any hasDocumentFormattingProvider;
    std::any hasDocumentSelectionFormattingProvider;
    std::any hasMultipleDocumentFormattingProvider;
    std::any hasMultipleDocumentSelectionFormattingProvider;
    std::any hasSignatureHelpProvider;
    std::any hasInlayHintsProvider;
    std::any isInEmbeddedEditor;
    std::any languageFeaturesService;
    std::vector<std::any> decorationIds;
    std::any isChangingDecorations;
    std::any decorations;
};

// 对位 widget/codeEditor/codeEditorWidget.ts :2093 interface ICodeEditorWidgetOptions
struct ICodeEditorWidgetOptions
{
    std::optional<bool> isSimpleWidget;
    std::optional<std::vector<std::any>> contributions;
    std::optional<std::any> telemetryData;
    std::optional<std::any> contextMenuId;
    std::optional<std::map<QString, std::any>> contextKeyValues;
};

// 对位 widget/codeEditor/codeEditorWidget.ts :2127 class ModelData
class ModelData
{
public:
    std::any model;
    std::any viewModel;
    std::any view;
    std::any hasRealView;
    std::any listenersToRemove;
    std::any attachedView;
};

// 对位 widget/codeEditor/codeEditorWidget.ts :2154 class BooleanEventEmitter
class BooleanEventEmitter
{
public:
    std::any onDidChangeToTrue;
    std::any onDidChangeToFalse;
    std::any value;
    std::any emitterOptions;
};

// 对位 widget/codeEditor/codeEditorWidget.ts :2191 class InteractionEmitter
template <typename T> class InteractionEmitter
{
public:
    std::any contributions;
    std::any deliveryQueue;
};

// 对位 widget/codeEditor/codeEditorWidget.ts :2206 class EditorContextKeysManager
class EditorContextKeysManager
{
public:
    std::any editor;
    std::any editorSimpleInput;
    std::any editorFocus;
    std::any textInputFocus;
    std::any editorTextFocus;
    std::any tabMovesFocus;
    std::any editorReadonly;
    std::any inDiffEditor;
    std::any editorColumnSelection;
    std::any hasMultipleSelections;
    std::any hasNonEmptySelection;
    std::any canUndo;
    std::any canRedo;
    std::any contextKeyService;
};

// 对位 widget/codeEditor/codeEditorWidget.ts :2295 class EditorModeContext
class EditorModeContext
{
public:
    std::any langId;
    std::any hasCompletionItemProvider;
    std::any hasCodeActionsProvider;
    std::any hasCodeLensProvider;
    std::any hasDefinitionProvider;
    std::any hasDeclarationProvider;
    std::any hasImplementationProvider;
    std::any hasTypeDefinitionProvider;
    std::any hasHoverProvider;
    std::any hasDocumentHighlightProvider;
    std::any hasDocumentSymbolProvider;
    std::any hasReferenceProvider;
    std::any hasRenameProvider;
    std::any hasDocumentFormattingProvider;
    std::any hasDocumentSelectionFormattingProvider;
    std::any hasMultipleDocumentFormattingProvider;
    std::any hasMultipleDocumentSelectionFormattingProvider;
    std::any hasSignatureHelpProvider;
    std::any hasInlayHintsProvider;
    std::any isInEmbeddedEditor;
    std::any editor;
    std::any contextKeyService;
    std::any languageFeaturesService;
    std::vector<std::any> decorationIds;
    std::any isChangingDecorations;
    std::any decorations;
};

// 对位 widget/codeEditor/codeEditorWidget.ts :2431 class EditorDecorationsCollection
class EditorDecorationsCollection
{
public:
    std::vector<std::any> decorationIds;
    std::any isChangingDecorations;
    std::any editor;
    std::any decorations;
};

} // namespace nextpilot::plotscope::editor::widget_codeEditor_codeEditorWidget
