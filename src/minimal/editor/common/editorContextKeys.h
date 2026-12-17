// 本文件对位 VSCode 1.148.0 src/vs/editor/common/editorContextKeys.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::editorContextKeys {

// 对位 editorContextKeys.ts :9 namespace EditorContextKeys
struct EditorContextKeys
{ // 对位 namespace EditorContextKeys
    static std::any editorSimpleInput;
    static std::any editorTextFocus;
    static std::any focus;
    static std::any textInputFocus;
    static std::any readOnly;
    static std::any inDiffEditor;
    static std::any isEmbeddedDiffEditor;
    static std::any inMultiDiffEditor;
    static std::any multiDiffEditorAllCollapsed;
    static std::any multiDiffEditorItemAllUnchangedRegionsShown;
    static std::any multiDiffEditorRenderSideBySide;
    static std::any hasChanges;
    static std::any comparingMovedCode;
    static std::any accessibleDiffViewerVisible;
    static std::any diffEditorRenderSideBySideInlineBreakpointReached;
    static std::any diffEditorInlineMode;
    static std::any diffEditorTemporaryInlineMode;
    static std::any diffEditorAutomaticRenderSideBySide;
    static std::any diffEditorOriginalWritable;
    static std::any diffEditorModifiedWritable;
    static std::any diffEditorOriginalUri;
    static std::any diffEditorModifiedUri;
    static std::any columnSelection;
    static std::any writable;
    static std::any hasNonEmptySelection;
    static std::any hasOnlyEmptySelection;
    static std::any hasMultipleSelections;
    static std::any hasSingleSelection;
    static std::any tabMovesFocus;
    static std::any tabDoesNotMoveFocus;
    static std::any isInEmbeddedEditor;
    static std::any canUndo;
    static std::any canRedo;
    static std::any hoverVisible;
    static std::any hoverFocused;
    static std::any stickyScrollFocused;
    static std::any stickyScrollVisible;
    static std::any standaloneColorPickerVisible;
    static std::any standaloneColorPickerFocused;
    static std::any isComposing;
    static std::any inCompositeEditor;
    static std::any notInCompositeEditor;
    static std::any languageId;
    static std::any hasCompletionItemProvider;
    static std::any hasCodeActionsProvider;
    static std::any hasCodeLensProvider;
    static std::any hasDefinitionProvider;
    static std::any hasDeclarationProvider;
    static std::any hasImplementationProvider;
    static std::any hasTypeDefinitionProvider;
    static std::any hasHoverProvider;
    static std::any hasDocumentHighlightProvider;
    static std::any hasDocumentSymbolProvider;
    static std::any hasReferenceProvider;
    static std::any hasRenameProvider;
    static std::any hasSignatureHelpProvider;
    static std::any hasInlayHintsProvider;
    static std::any hasDocumentFormattingProvider;
    static std::any hasDocumentSelectionFormattingProvider;
    static std::any hasMultipleDocumentFormattingProvider;
    static std::any hasMultipleDocumentSelectionFormattingProvider;
    static std::any selectionHasDiagnostics;
};

} // namespace nextpilot::plotscope::editor::editorContextKeys
