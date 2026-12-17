// 本文件对位 VSCode 1.148.0 src/vs/editor/common/model/textModel.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::textModel {

// 对位 textModel.ts :175 const enum StringOffsetValidationType
enum class StringOffsetValidationType
{
    Relaxed = 0,
    SurrogatePairs = 1,
};

struct ITextStream;
class TextModelSnapshot;
class TextModel;
struct IDecorationsTreesHost;
class DecorationsTrees;
class DecorationOptions;
class ModelDecorationOverviewRulerOptions;
class ModelDecorationGlyphMarginOptions;
class ModelDecorationMinimapOptions;
class ModelDecorationInjectedTextOptions;
class ModelDecorationOptions;
class DidChangeDecorationsEmitter;
class DidChangeContentEmitter;

// 对位 textModel.ts :59 function createTextBufferFactory
inline std::any createTextBufferFactory() { return {}; }

// 对位 textModel.ts :65 interface ITextStream
struct ITextStream
{
};

// 对位 textModel.ts :72 function createTextBufferFactoryFromStream
inline std::any createTextBufferFactoryFromStream() { return {}; }

// 对位 textModel.ts :100 function createTextBufferFactoryFromSnapshot
inline std::any createTextBufferFactoryFromSnapshot() { return {}; }

// 对位 textModel.ts :111 function createTextBuffer
inline std::any createTextBuffer() { return {}; }

// 对位 textModel.ts :129 class TextModelSnapshot
class TextModelSnapshot
{
public:
    std::any source;
    bool eos;
    std::any isForSimpleWidget;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any detectIndentation;
    std::any defaultEOL;
    std::any trimAutoWhitespace;
    std::any largeFileOptimizations;
    std::any bracketPairColorizationOptions;
    std::any onWillDispose;
    std::any onDidChangeDecorations;
    std::any onDidChangeOptions;
    std::any onDidChangeAttached;
    std::any onDidChangeLineHeight;
    std::any onDidChangeFont;
    std::any eventEmitter;
    QString id;
    std::any associatedResource;
    double attachedEditorCount;
    std::any buffer;
    std::any bufferDisposable;
    std::any options;
    bool isDisposed;
    bool isDisposing;
    double versionId;
    double alternativeVersionId;
    std::any initialUndoRedoSnapshot;
    bool isTooLargeForSyncing;
    bool isTooLargeForTokenization;
    bool isTooLargeForHeapOperation;
    std::any commandManager;
    bool isUndoing;
    bool isRedoing;
    std::any trimAutoWhitespaceLines;
    QString instanceId;
    std::any deltaDecorationCallCnt;
    double lastDecorationId;
    std::any decorations;
    std::any decorationsTree;
    std::any decorationProvider;
    std::any fontTokenDecorationsProvider;
    std::any tokenizationTextModelPart;
    std::any bracketPairs;
    std::any guidesTextModelPart;
    std::any languageIdOrSelection;
    std::any creationOptions;
    std::any changes;
    std::any range;
    std::any rangeOffset;
    std::any rangeLength;
    std::any text;
    std::any eol;
    std::any isEolChange;
    std::any isFlush;
    std::any detailedReasons;
    std::any detailedReasonsChangeLengths;
    std::function<void()> addDecoration;
    std::function<void()> changeDecoration;
    std::function<void()> changeDecorationOptions;
    std::function<void()> removeDecoration;
    std::function<void()> deltaDecorations;
    std::any tokenMetadata;
    std::any decorationsTree0;
    std::any decorationsTree1;
    std::any injectedTextDecorationsTree;
    std::any color;
    std::any darkColor;
    std::any position;
    std::any resolvedColor;
    std::any persistLane;
    std::any sectionHeaderStyle;
    std::any sectionHeaderText;
    QString content;
    std::any tokens;
    std::any inlineClassName;
    bool inlineClassNameAffectsLetterSpacing;
    std::any widthInEm;
    std::any attachedData;
    std::any cursorStops;
    QString description;
    std::any blockClassName;
    std::any blockIsAfterEnd;
    std::optional<std::any> blockDoesNotCollapse;
    std::any blockPadding;
    std::any stickiness;
    double zIndex;
    std::any className;
    std::any shouldFillLineOnLineBreak;
    std::any hoverMessage;
    std::optional<std::any> hoverMessageCopyContent;
    std::any glyphMarginHoverMessage;
    bool isWholeLine;
    std::any lineHeight;
    std::any fontSize;
    bool showIfCollapsed;
    bool collapseOnReplaceEdit;
    std::any overviewRuler;
    std::any minimap;
    std::optional<std::any> glyphMargin;
    std::any glyphMarginClassName;
    std::any linesDecorationsClassName;
    std::any lineNumberClassName;
    std::any lineNumberHoverMessage;
    std::any linesDecorationsTooltip;
    std::any firstLineDecorationClassName;
    std::any marginClassName;
    std::any beforeContentClassName;
    std::any afterContentClassName;
    std::any after;
    std::any before;
    std::any hideInCommentTokens;
    std::any hideInStringTokens;
    std::any affectsFont;
    std::optional<std::any> textDirection;
    std::any actual;
    std::any event;
    double deferredCnt;
    bool shouldFireDeferred;
    bool affectsMinimap;
    bool affectsOverviewRuler;
    std::any affectedInjectedTextLines;
    std::any affectedLineHeights;
    std::any affectedFontLines;
    bool affectsGlyphMargin;
    bool affectsLineNumber;
    std::any emitter;
    std::any deferredEvent;
};

// 对位 textModel.ts :186 class TextModel
class TextModel
{
public:
    std::any isForSimpleWidget;
    std::any tabSize;
    std::any indentSize;
    std::any insertSpaces;
    std::any detectIndentation;
    std::any defaultEOL;
    std::any trimAutoWhitespace;
    std::any largeFileOptimizations;
    std::any bracketPairColorizationOptions;
    std::any onWillDispose;
    std::any onDidChangeDecorations;
    std::any onDidChangeOptions;
    std::any onDidChangeAttached;
    std::any onDidChangeLineHeight;
    std::any onDidChangeFont;
    std::any eventEmitter;
    QString id;
    std::any associatedResource;
    double attachedEditorCount;
    std::any buffer;
    std::any bufferDisposable;
    std::any options;
    bool isDisposed;
    bool isDisposing;
    double versionId;
    double alternativeVersionId;
    std::any initialUndoRedoSnapshot;
    bool isTooLargeForSyncing;
    bool isTooLargeForTokenization;
    bool isTooLargeForHeapOperation;
    std::any commandManager;
    bool isUndoing;
    bool isRedoing;
    std::any trimAutoWhitespaceLines;
    QString instanceId;
    std::any deltaDecorationCallCnt;
    double lastDecorationId;
    std::any decorations;
    std::any decorationsTree;
    std::any decorationProvider;
    std::any fontTokenDecorationsProvider;
    std::any tokenizationTextModelPart;
    std::any bracketPairs;
    std::any guidesTextModelPart;
    std::any source;
    std::any languageIdOrSelection;
    std::any creationOptions;
    std::any changes;
    std::any range;
    std::any rangeOffset;
    std::any rangeLength;
    std::any text;
    std::any eol;
    std::any isEolChange;
    std::any isFlush;
    std::any detailedReasons;
    std::any detailedReasonsChangeLengths;
    std::function<void()> addDecoration;
    std::function<void()> changeDecoration;
    std::function<void()> changeDecorationOptions;
    std::function<void()> removeDecoration;
    std::function<void()> deltaDecorations;
    std::any tokenMetadata;
    std::any decorationsTree0;
    std::any decorationsTree1;
    std::any injectedTextDecorationsTree;
    std::any color;
    std::any darkColor;
    std::any position;
    std::any resolvedColor;
    std::any persistLane;
    std::any sectionHeaderStyle;
    std::any sectionHeaderText;
    QString content;
    std::any tokens;
    std::any inlineClassName;
    bool inlineClassNameAffectsLetterSpacing;
    std::any widthInEm;
    std::any attachedData;
    std::any cursorStops;
    QString description;
    std::any blockClassName;
    std::any blockIsAfterEnd;
    std::optional<std::any> blockDoesNotCollapse;
    std::any blockPadding;
    std::any stickiness;
    double zIndex;
    std::any className;
    std::any shouldFillLineOnLineBreak;
    std::any hoverMessage;
    std::optional<std::any> hoverMessageCopyContent;
    std::any glyphMarginHoverMessage;
    bool isWholeLine;
    std::any lineHeight;
    std::any fontSize;
    bool showIfCollapsed;
    bool collapseOnReplaceEdit;
    std::any overviewRuler;
    std::any minimap;
    std::optional<std::any> glyphMargin;
    std::any glyphMarginClassName;
    std::any linesDecorationsClassName;
    std::any lineNumberClassName;
    std::any lineNumberHoverMessage;
    std::any linesDecorationsTooltip;
    std::any firstLineDecorationClassName;
    std::any marginClassName;
    std::any beforeContentClassName;
    std::any afterContentClassName;
    std::any after;
    std::any before;
    std::any hideInCommentTokens;
    std::any hideInStringTokens;
    std::any affectsFont;
    std::optional<std::any> textDirection;
    std::any actual;
    std::any event;
    double deferredCnt;
    bool shouldFireDeferred;
    bool affectsMinimap;
    bool affectsOverviewRuler;
    std::any affectedInjectedTextLines;
    std::any affectedLineHeights;
    std::any affectedFontLines;
    bool affectsGlyphMargin;
    bool affectsLineNumber;
    std::any emitter;
    std::any deferredEvent;
};

// 对位 textModel.ts :2135 function getLineTokensWithInjections
inline std::any getLineTokensWithInjections() { return {}; }

// 对位 textModel.ts :2166 function indentOfLine
inline std::any indentOfLine() { return {}; }

// 对位 textModel.ts :2192 interface IDecorationsTreesHost
struct IDecorationsTreesHost
{
};

// 对位 textModel.ts :2197 class DecorationsTrees
class DecorationsTrees
{
public:
    std::any decorationsTree0;
    std::any decorationsTree1;
    std::any injectedTextDecorationsTree;
};

// 对位 textModel.ts :2359 class DecorationOptions
class DecorationOptions
{
public:
    std::any color;
    std::any darkColor;
};

// 对位 textModel.ts :2370 class ModelDecorationOverviewRulerOptions
class ModelDecorationOverviewRulerOptions
{
public:
    std::any position;
    std::any resolvedColor;
};

// 对位 textModel.ts :2407 class ModelDecorationGlyphMarginOptions
class ModelDecorationGlyphMarginOptions
{
public:
    std::any position;
    std::any persistLane;
};

// 对位 textModel.ts :2417 class ModelDecorationMinimapOptions
class ModelDecorationMinimapOptions
{
public:
    std::any position;
    std::any sectionHeaderStyle;
    std::any sectionHeaderText;
    std::any resolvedColor;
};

// 对位 textModel.ts :2454 class ModelDecorationInjectedTextOptions
class ModelDecorationInjectedTextOptions
{
public:
    QString content;
    std::any tokens;
    std::any inlineClassName;
    bool inlineClassNameAffectsLetterSpacing;
    std::any widthInEm;
    std::any attachedData;
    std::any cursorStops;
};

// 对位 textModel.ts :2481 class ModelDecorationOptions
class ModelDecorationOptions
{
public:
    QString description;
    std::any blockClassName;
    std::any blockIsAfterEnd;
    std::optional<std::any> blockDoesNotCollapse;
    std::any blockPadding;
    std::any stickiness;
    double zIndex;
    std::any className;
    std::any shouldFillLineOnLineBreak;
    std::any hoverMessage;
    std::optional<std::any> hoverMessageCopyContent;
    std::any glyphMarginHoverMessage;
    bool isWholeLine;
    std::any lineHeight;
    std::any fontSize;
    bool showIfCollapsed;
    bool collapseOnReplaceEdit;
    std::any overviewRuler;
    std::any minimap;
    std::optional<std::any> glyphMargin;
    std::any glyphMarginClassName;
    std::any linesDecorationsClassName;
    std::any lineNumberClassName;
    std::any lineNumberHoverMessage;
    std::any linesDecorationsTooltip;
    std::any firstLineDecorationClassName;
    std::any marginClassName;
    std::any inlineClassName;
    bool inlineClassNameAffectsLetterSpacing;
    std::any beforeContentClassName;
    std::any afterContentClassName;
    std::any after;
    std::any before;
    std::any hideInCommentTokens;
    std::any hideInStringTokens;
    std::any affectsFont;
    std::optional<std::any> textDirection;
};

// 对位 textModel.ts :2590 class DidChangeDecorationsEmitter
class DidChangeDecorationsEmitter
{
public:
    std::any actual;
    std::any event;
    double deferredCnt;
    bool shouldFireDeferred;
    bool affectsMinimap;
    bool affectsOverviewRuler;
    std::any affectedInjectedTextLines;
    std::any affectedLineHeights;
    std::any affectedFontLines;
    bool affectsGlyphMargin;
    bool affectsLineNumber;
};

// 对位 textModel.ts :2702 class DidChangeContentEmitter
class DidChangeContentEmitter
{
public:
    std::any emitter;
    std::any event;
    double deferredCnt;
    std::any deferredEvent;
};

} // namespace nextpilot::plotscope::editor::textModel
