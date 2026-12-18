// 本文件由工具从 VSCode 1.148.0 src/vs/editor/common/config/editorOptions.ts 机械对位生成。
// 一比一承载：符号名/枚举值/字段名与基准一致；类型保守映射（本文件类型用真名，
// 外部/复杂 TS 类型映射到 std::any/QString/std::vector/std::map/std::optional）。
// const enum 的隐式枚举值按声明顺序显式编号。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::config {

// 非 export 基类（对位 editorOptions.ts :1149 BaseEditorOption / :1205 ComputedEditorOption）
class BaseEditorOption
{
public:
    virtual ~BaseEditorOption() = default;
    virtual std::any validate(std::any value) const { return value; }
    virtual std::any defaultValue() const { return {}; }
};

class ComputedEditorOption
{
public:
    virtual ~ComputedEditorOption() = default;
    virtual std::any compute(std::any options) const { return {}; }
};

// ===== 枚举（对位基准 const enum / enum，前置定义）=====
// 对位 editorOptions.ts :42 const enum EditorAutoIndentStrategy
enum class EditorAutoIndentStrategy
{
    None = 0,
    Keep = 1,
    Brackets = 2,
    Advanced = 3,
    Full = 4,
};

// 对位 editorOptions.ts :1588 const enum TextEditorCursorBlinkingStyle
enum class TextEditorCursorBlinkingStyle
{
    Hidden = 0,
    Blink = 1,
    Smooth = 2,
    Phase = 3,
    Expand = 4,
    Solid = 5,
};

// 对位 editorOptions.ts :1635 enum TextEditorCursorStyle
enum class TextEditorCursorStyle
{
    Line = 1,
    Block = 2,
    Underline = 3,
    LineThin = 4,
    BlockOutline = 5,
    UnderlineThin = 6,
};

// 对位 editorOptions.ts :2575 const enum RenderMinimap
enum class RenderMinimap
{
    None = 0,
    Text = 1,
    Blocks = 2,
};

// 对位 editorOptions.ts :3205 enum ShowLightbulbIconMode
enum class ShowLightbulbIconMode
{
};

// 对位 editorOptions.ts :4014 const enum RenderLineNumbersType
enum class RenderLineNumbersType
{
    Off = 0,
    On = 1,
    Relative = 2,
    Interval = 3,
    Custom = 4,
};

// 对位 editorOptions.ts :5718 const enum WrappingIndent
enum class WrappingIndent
{
    None = 0,
    Same = 1,
    Indent = 2,
    DeepIndent = 3,
};

// 对位 editorOptions.ts :5959 const enum EditorOption
enum class EditorOption
{
    acceptSuggestionOnCommitCharacter = 0,
    acceptSuggestionOnEnter = 1,
    accessibilitySupport = 2,
    accessibilityPageSize = 3,
    allowOverflow = 4,
    allowVariableLineHeights = 5,
    allowVariableFonts = 6,
    allowVariableFontsInAccessibilityMode = 7,
    ariaLabel = 8,
    ariaRequired = 9,
    autoClosingBrackets = 10,
    autoClosingComments = 11,
    screenReaderAnnounceInlineSuggestion = 12,
    autoClosingDelete = 13,
    autoClosingOvertype = 14,
    autoClosingQuotes = 15,
    autoIndent = 16,
    autoIndentOnPaste = 17,
    autoIndentOnPasteWithinString = 18,
    automaticLayout = 19,
    autoSurround = 20,
    bracketPairColorization = 21,
    guides = 22,
    codeLens = 23,
    codeLensFontFamily = 24,
    codeLensFontSize = 25,
    colorDecorators = 26,
    colorDecoratorsLimit = 27,
    columnSelection = 28,
    comments = 29,
    contextmenu = 30,
    copyWithSyntaxHighlighting = 31,
    cursorBlinking = 32,
    cursorSmoothCaretAnimation = 33,
    cursorStyle = 34,
    cursorSurroundingLines = 35,
    cursorSurroundingLinesStyle = 36,
    cursorWidth = 37,
    cursorHeight = 38,
    disableLayerHinting = 39,
    disableMonospaceOptimizations = 40,
    domReadOnly = 41,
    dragAndDrop = 42,
    dropIntoEditor = 43,
    editContext = 44,
    emptySelectionClipboard = 45,
    experimentalGpuAcceleration = 46,
    experimentalWhitespaceRendering = 47,
    extraEditorClassName = 48,
    fastScrollSensitivity = 49,
    find = 50,
    fixedOverflowWidgets = 51,
    folding = 52,
    foldingStrategy = 53,
    foldingHighlight = 54,
    foldingImportsByDefault = 55,
    foldingMaximumRegions = 56,
    unfoldOnClickAfterEndOfLine = 57,
    fontFamily = 58,
    fontInfo = 59,
    fontLigatures = 60,
    fontSize = 61,
    fontWeight = 62,
    fontVariations = 63,
    formatOnPaste = 64,
    formatOnType = 65,
    glyphMargin = 66,
    gotoLocation = 67,
    hideCursorInOverviewRuler = 68,
    hover = 69,
    inDiffEditor = 70,
    inlineSuggest = 71,
    letterSpacing = 72,
    lightbulb = 73,
    lineDecorationsWidth = 74,
    lineHeight = 75,
    lineNumbers = 76,
    lineNumbersMinChars = 77,
    linkedEditing = 78,
    links = 79,
    markdownImages = 80,
    matchBrackets = 81,
    minimap = 82,
    mouseStyle = 83,
    mouseWheelScrollSensitivity = 84,
    mouseWheelZoom = 85,
    multiCursorMergeOverlapping = 86,
    multiCursorModifier = 87,
    mouseMiddleClickAction = 88,
    multiCursorPaste = 89,
    multiCursorLimit = 90,
    occurrencesHighlight = 91,
    occurrencesHighlightDelay = 92,
    occurrencesHighlightFromAllProviders = 93,
    overtypeCursorStyle = 94,
    overtypeOnPaste = 95,
    overviewRulerBorder = 96,
    overviewRulerLanes = 97,
    padding = 98,
    pasteAs = 99,
    parameterHints = 100,
    peekWidgetDefaultFocus = 101,
    placeholder = 102,
    definitionLinkOpensInPeek = 103,
    quickSuggestions = 104,
    quickSuggestionsDelay = 105,
    readOnly = 106,
    readOnlyMessage = 107,
    renameOnType = 108,
    renderRichScreenReaderContent = 109,
    renderControlCharacters = 110,
    renderFinalNewline = 111,
    renderLineHighlight = 112,
    renderLineHighlightOnlyWhenFocus = 113,
    renderValidationDecorations = 114,
    renderWhitespace = 115,
    revealHorizontalRightPadding = 116,
    roundedSelection = 117,
    rulers = 118,
    scrollbar = 119,
    scrollBeyondLastColumn = 120,
    scrollBeyondLastLine = 121,
    scrollPredominantAxis = 122,
    selectionClipboard = 123,
    selectionHighlight = 124,
    selectionHighlightMaxLength = 125,
    selectionHighlightMultiline = 126,
    selectedTextMatchMode = 127,
    selectOnLineNumbers = 128,
    showFoldingControls = 129,
    showUnused = 130,
    snippetSuggestions = 131,
    smartSelect = 132,
    smoothScrolling = 133,
    stickyScroll = 134,
    stickyTabStops = 135,
    stopRenderingLineAfter = 136,
    suggest = 137,
    suggestFontSize = 138,
    suggestLineHeight = 139,
    suggestOnTriggerCharacters = 140,
    suggestSelection = 141,
    tabCompletion = 142,
    tabIndex = 143,
    trimWhitespaceOnDelete = 144,
    unicodeHighlighting = 145,
    unusualLineTerminators = 146,
    useShadowDOM = 147,
    useTabStops = 148,
    wordBreak = 149,
    wordSegmenterLocales = 150,
    wordSeparators = 151,
    wordWrap = 152,
    wordWrapBreakAfterCharacters = 153,
    wordWrapBreakBeforeCharacters = 154,
    wordWrapColumn = 155,
    wordWrapOverride1 = 156,
    wordWrapOverride2 = 157,
    wrappingIndent = 158,
    wrappingStrategy = 159,
    showDeprecated = 160,
    inertialScroll = 161,
    inlayHints = 162,
    wrapOnEscapedLineFeeds = 163,
    wordWrapIndicator = 164,
    effectiveCursorStyle = 165,
    editorClassName = 166,
    pixelRatio = 167,
    tabFocusMode = 168,
    layoutInfo = 169,
    wrappingInfo = 170,
    defaultColorDecorators = 171,
    colorDecoratorsActivatedOn = 172,
    inlineCompletionsAccessibilityVerbose = 173,
    effectiveEditContext = 174,
    scrollOnMiddleClick = 175,
    effectiveAllowVariableFonts = 176,
    doubleClickSelectsBlock = 177,
    fullwidthCharacterWidth = 178,
    effectiveFullwidthCharacterWidth = 179,
    autoIndentFromString = 180,
    cursorBlinkingStyleFromString = 181,
    cursorStyleFromString = 182,
    multiCursorModifierFromString = 183,
};

struct IEditorOptions;
struct IDiffEditorBaseOptions;
struct IDiffEditorOptions;
class ConfigurationChangedEvent;
struct IComputedEditorOptions;
struct IEnvironmentalOptions;
class ComputeOptionsMemory;
struct IEditorOption;
class BaseEditorOption;
class ApplyUpdateResult;
class ComputedEditorOption;
class SimpleEditorOption;
class EditorBooleanOption;
class EditorIntOption;
class EditorFloatOption;
class EditorStringOption;
class EditorStringEnumOption;
class EditorEnumOption;
class EditorAccessibilitySupport;
struct IEditorCommentsOptions;
class EditorComments;
class EditorClassName;
class EditorEmptySelectionClipboard;
struct IEditorFindOptions;
class EditorFind;
class EditorFontLigatures;
class EditorFontVariations;
class EditorFontInfo;
class EffectiveCursorStyle;
class EffectiveEditContextEnabled;
class EffectiveAllowVariableFonts;
class EffectiveFullwidthCharacterWidth;
class EditorFontSize;
class EditorFontWeight;
struct IGotoLocationOptions;
class EditorGoToLocation;
struct IEditorHoverOptions;
class EditorHover;
struct IEditorMarkdownImagesOptions;
class EditorMarkdownImages;
struct OverviewRulerPosition;
struct EditorLayoutInfo;
struct EditorMinimapLayoutInfo;
struct EditorLayoutInfoComputerEnv;
struct IEditorLayoutComputerInput;
struct IMinimapLayoutInput;
class EditorLayoutInfoComputer;
class WrappingStrategy;
struct IEditorLightbulbOptions;
class EditorLightbulb;
struct IEditorStickyScrollOptions;
class EditorStickyScroll;
struct IEditorInlayHintsOptions;
class EditorInlayHints;
class EditorLineDecorationsWidth;
class EditorLineHeight;
struct IEditorMinimapOptions;
class EditorMinimap;
struct IEditorPaddingOptions;
class EditorPadding;
struct IEditorParameterHintOptions;
class EditorParameterHints;
class EditorPixelRatio;
class PlaceholderOption;
struct IQuickSuggestionsOptions;
struct InternalQuickSuggestionsOptions;
class EditorQuickSuggestions;
struct InternalEditorRenderLineNumbersOptions;
class EditorRenderLineNumbersOption;
struct IRulerOption;
class EditorRulers;
class ReadonlyMessage;
struct IEditorScrollbarOptions;
struct InternalEditorScrollbarOptions;
class EditorScrollbar;
struct IUnicodeHighlightOptions;
class UnicodeHighlight;
struct IInlineSuggestOptions;
class InlineEditorSuggest;
struct IBracketPairColorizationOptions;
class BracketPairColorization;
struct IGuidesOptions;
class GuideOptions;
struct ISuggestOptions;
class EditorSuggest;
struct ISmartSelectOptions;
class SmartSelect;
class EditorTabFocusMode;
class WordSegmenterLocales;
class WrappingIndentOption;
struct EditorWrappingInfo;
class EditorWrappingInfoComputer;
struct IDropIntoEditorOptions;
class EditorDropIntoEditor;
struct IPasteAsOptions;
class EditorPasteAs;

// ===== 接口 / 类 / 类型别名 / 常量 / 函数 =====
// 对位 editorOptions.ts :25 type EditorAutoClosingStrategy
using EditorAutoClosingStrategy = QString;

// 对位 editorOptions.ts :30 type EditorAutoSurroundStrategy
using EditorAutoSurroundStrategy = QString;

// 对位 editorOptions.ts :35 type EditorAutoClosingEditStrategy
using EditorAutoClosingEditStrategy = QString;

// 对位 editorOptions.ts :37 type Unknown
using Unknown = std::any;

// 对位 editorOptions.ts :53 interface IEditorOptions
struct IEditorOptions
{
    std::optional<bool> inDiffEditor;
    std::optional<bool> allowVariableLineHeights;
    std::optional<bool> allowVariableFonts;
    std::optional<bool> allowVariableFontsInAccessibilityMode;
    std::optional<QString> ariaLabel;
    std::optional<bool> ariaRequired;
    std::optional<bool> screenReaderAnnounceInlineSuggestion;
    std::optional<double> tabIndex;
    std::optional<std::vector<std::any>> rulers;
    std::optional<std::vector<std::any>> wordSegmenterLocales;
    std::optional<QString> wordSeparators;
    std::optional<bool> selectionClipboard;
    std::optional<std::any> lineNumbers;
    std::optional<double> cursorSurroundingLines;
    std::optional<QString> cursorSurroundingLinesStyle;
    std::optional<QString> renderFinalNewline;
    std::optional<QString> unusualLineTerminators;
    std::optional<bool> selectOnLineNumbers;
    std::optional<double> lineNumbersMinChars;
    std::optional<bool> glyphMargin;
    std::optional<std::any> lineDecorationsWidth;
    std::optional<double> revealHorizontalRightPadding;
    std::optional<bool> roundedSelection;
    std::optional<QString> extraEditorClassName;
    std::optional<bool> readOnly;
    std::optional<std::any> readOnlyMessage;
    std::optional<bool> domReadOnly;
    std::optional<bool> linkedEditing;
    std::optional<bool> renameOnType;
    std::optional<QString> renderValidationDecorations;
    std::optional<std::any> scrollbar;
    std::optional<std::any> stickyScroll;
    std::optional<std::any> minimap;
    std::optional<std::any> find;
    std::optional<bool> fixedOverflowWidgets;
    std::optional<bool> allowOverflow;
    std::optional<double> overviewRulerLanes;
    std::optional<bool> overviewRulerBorder;
    std::optional<QString> cursorBlinking;
    std::optional<bool> mouseWheelZoom;
    std::optional<QString> mouseStyle;
    std::optional<QString> cursorSmoothCaretAnimation;
    std::optional<QString> cursorStyle;
    std::optional<QString> overtypeCursorStyle;
    std::optional<bool> overtypeOnPaste;
    std::optional<double> cursorWidth;
    std::optional<double> cursorHeight;
    std::optional<std::any> fontLigatures;
    std::optional<std::any> fontVariations;
    std::optional<QString> defaultColorDecorators;
    std::optional<bool> disableLayerHinting;
    std::optional<bool> disableMonospaceOptimizations;
    std::optional<bool> hideCursorInOverviewRuler;
    std::optional<bool> scrollBeyondLastLine;
    std::optional<bool> scrollOnMiddleClick;
    std::optional<double> scrollBeyondLastColumn;
    std::optional<bool> smoothScrolling;
    std::optional<bool> automaticLayout;
    std::optional<QString> wordWrap;
    std::optional<bool> wordWrapIndicator;
    std::optional<QString> wordWrapOverride1;
    std::optional<QString> wordWrapOverride2;
    std::optional<double> wordWrapColumn;
    std::optional<QString> wrappingIndent;
    std::optional<QString> wrappingStrategy;
    std::optional<bool> wrapOnEscapedLineFeeds;
    std::optional<QString> wordWrapBreakBeforeCharacters;
    std::optional<QString> wordWrapBreakAfterCharacters;
    std::optional<QString> wordBreak;
    std::optional<double> stopRenderingLineAfter;
    std::optional<std::any> hover;
    std::optional<std::any> markdownImages;
    std::optional<bool> links;
    std::optional<bool> colorDecorators;
    std::optional<QString> colorDecoratorsActivatedOn;
    std::optional<double> colorDecoratorsLimit;
    std::optional<std::any> comments;
    std::optional<bool> contextmenu;
    std::optional<double> mouseWheelScrollSensitivity;
    std::optional<double> fastScrollSensitivity;
    std::optional<bool> scrollPredominantAxis;
    std::optional<bool> inertialScroll;
    std::optional<bool> columnSelection;
    std::optional<QString> multiCursorModifier;
    std::optional<bool> multiCursorMergeOverlapping;
    std::optional<QString> multiCursorPaste;
    std::optional<double> multiCursorLimit;
    std::optional<std::any> mouseMiddleClickAction;
    std::optional<QString> accessibilitySupport;
    std::optional<double> accessibilityPageSize;
    std::optional<std::any> suggest;
    std::optional<std::any> inlineSuggest;
    std::optional<std::any> smartSelect;
    std::optional<std::any> gotoLocation;
    std::optional<std::any> quickSuggestions;
    std::optional<double> quickSuggestionsDelay;
    std::optional<std::any> padding;
    std::optional<std::any> parameterHints;
    std::optional<std::any> autoClosingBrackets;
    std::optional<std::any> autoClosingComments;
    std::optional<std::any> autoClosingQuotes;
    std::optional<std::any> autoClosingDelete;
    std::optional<std::any> autoClosingOvertype;
    std::optional<std::any> autoSurround;
    std::optional<QString> autoIndent;
    std::optional<bool> autoIndentOnPaste;
    std::optional<bool> autoIndentOnPasteWithinString;
    std::optional<bool> stickyTabStops;
    std::optional<bool> formatOnType;
    std::optional<bool> formatOnPaste;
    std::optional<QString> fullwidthCharacterWidth;
    std::optional<bool> doubleClickSelectsBlock;
    std::optional<bool> dragAndDrop;
    std::optional<bool> suggestOnTriggerCharacters;
    std::optional<QString> acceptSuggestionOnEnter;
    std::optional<bool> acceptSuggestionOnCommitCharacter;
    std::optional<QString> snippetSuggestions;
    std::optional<bool> emptySelectionClipboard;
    std::optional<bool> copyWithSyntaxHighlighting;
    std::optional<QString> suggestSelection;
    std::optional<double> suggestFontSize;
    std::optional<double> suggestLineHeight;
    std::optional<QString> tabCompletion;
    std::optional<bool> selectionHighlight;
    std::optional<bool> selectionHighlightMultiline;
    std::optional<double> selectionHighlightMaxLength;
    std::optional<QString> selectedTextMatchMode;
    std::optional<QString> occurrencesHighlight;
    std::optional<double> occurrencesHighlightDelay;
    std::optional<bool> occurrencesHighlightFromAllProviders;
    std::optional<bool> codeLens;
    std::optional<QString> codeLensFontFamily;
    std::optional<double> codeLensFontSize;
    std::optional<std::any> lightbulb;
    std::optional<double> codeActionsOnSaveTimeout;
    std::optional<bool> folding;
    std::optional<QString> foldingStrategy;
    std::optional<bool> foldingHighlight;
    std::optional<bool> foldingImportsByDefault;
    std::optional<double> foldingMaximumRegions;
    std::optional<QString> showFoldingControls;
    std::optional<bool> unfoldOnClickAfterEndOfLine;
    std::optional<QString> matchBrackets;
    std::optional<QString> experimentalGpuAcceleration;
    std::optional<QString> experimentalWhitespaceRendering;
    std::optional<QString> renderWhitespace;
    std::optional<bool> renderControlCharacters;
    std::optional<QString> renderLineHighlight;
    std::optional<bool> renderLineHighlightOnlyWhenFocus;
    std::optional<bool> useTabStops;
    std::optional<bool> trimWhitespaceOnDelete;
    std::optional<QString> fontFamily;
    std::optional<QString> fontWeight;
    std::optional<double> fontSize;
    std::optional<double> lineHeight;
    std::optional<double> letterSpacing;
    std::optional<bool> showUnused;
    std::optional<QString> peekWidgetDefaultFocus;
    std::optional<std::any> placeholder;
    std::optional<bool> definitionLinkOpensInPeek;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<std::any> inlayHints;
    std::optional<bool> useShadowDOM;
    std::optional<std::any> guides;
    std::optional<std::any> unicodeHighlight;
    std::optional<std::any> bracketPairColorization;
    std::optional<std::any> dropIntoEditor;
    std::optional<bool> editContext;
    std::optional<bool> renderRichScreenReaderContent;
    std::optional<std::any> pasteAs;
    std::optional<bool> tabFocusMode;
    std::optional<bool> inlineCompletionsAccessibilityVerbose;
};

// 对位 editorOptions.ts :889 const MINIMAP_GUTTER_WIDTH
constexpr int MINIMAP_GUTTER_WIDTH = 8;

// 对位 editorOptions.ts :891 type DiffEditorViewMode
using DiffEditorViewMode = QString;

// 对位 editorOptions.ts :893 interface IDiffEditorBaseOptions
struct IDiffEditorBaseOptions
{
    std::optional<bool> enableSplitViewResizing;
    std::optional<double> splitViewDefaultRatio;
    std::optional<bool> renderSideBySide;
    std::optional<std::any> renderSideBySideInlineBreakpoint;
    std::optional<bool> useInlineViewWhenSpaceIsLimited;
    std::optional<bool> compactMode;
    std::optional<bool> hideOriginalLineNumbers;
    std::optional<double> maxComputationTime;
    std::optional<double> maxFileSize;
    std::optional<bool> ignoreTrimWhitespace;
    std::optional<bool> renderIndicators;
    std::optional<bool> renderMarginRevertIcon;
    std::optional<bool> renderGutterMenu;
    std::optional<bool> originalEditable;
    std::optional<bool> diffCodeLens;
    std::optional<bool> renderOverviewRuler;
    std::optional<QString> diffWordWrap;
    std::optional<QString> diffAlgorithm;
    std::optional<bool> accessibilityVerbose;
    std::optional<std::any> experimental;
    std::optional<bool> showMoves;
    std::optional<bool> showEmptyDecorations;
    std::optional<bool> useTrueInlineView;
    std::optional<bool> isInEmbeddedEditor;
    std::optional<bool> onlyShowAccessibleDiffViewer;
    std::optional<std::any> hideUnchangedRegions;
    std::optional<bool> enabled;
    std::optional<double> revealLineCount;
    std::optional<double> minimumLineCount;
    std::optional<double> contextLineCount;
};

// 对位 editorOptions.ts :1042 interface IDiffEditorOptions
struct IDiffEditorOptions : public IEditorOptions, public IDiffEditorBaseOptions
{
    // (类型别名式接口，无实例字段)
};

// 对位 editorOptions.ts :1048 type ValidDiffEditorBaseOptions
using ValidDiffEditorBaseOptions = std::any;

// 对位 editorOptions.ts :1055 class ConfigurationChangedEvent
class ConfigurationChangedEvent
{
public:
    std::vector<bool> values{};
    ConfigurationChangedEvent() = default;
    explicit ConfigurationChangedEvent(std::vector<bool> changedValues) : values(std::move(changedValues)) {}
    // 对位 editorOptions.ts:1064 public hasChanged(id: EditorOption): boolean
    bool hasChanged(EditorOption id) const
    {
        const std::size_t index = static_cast<std::size_t>(id);
        return index < values.size() && values.at(index);
    }
};

// 对位 editorOptions.ts :1071 interface IComputedEditorOptions
struct IComputedEditorOptions
{
    virtual std::any get(std::any id) const { return {}; }
};

// 对位 editorOptions.ts :1080 interface IEnvironmentalOptions
struct IEnvironmentalOptions
{
    std::any memory;
    double outerWidth;
    double outerHeight;
    std::any fontInfo;
    QString extraEditorClassName;
    bool isDominatedByLongLines;
    double viewLineCount;
    double lineNumbersDigitCount;
    bool emptySelectionClipboard;
    double pixelRatio;
    bool tabFocusMode;
    QString inputMode;
    std::any accessibilitySupport;
    double glyphMarginDecorationLaneCount;
    bool editContextSupported;
};

// 对位 editorOptions.ts :1101 class ComputeOptionsMemory
class ComputeOptionsMemory
{
public:
    std::any stableMinimapLayoutInput{};
    double stableFitMaxMinimapScale{};
    double stableFitRemainingWidth{};
    ComputeOptionsMemory() = default;
};

// 对位 editorOptions.ts :1114 interface IEditorOption
struct IEditorOption
{
    std::any id;
    QString name;
    std::any defaultValue;
    std::any schema;
    // TS method: validate(input: unknown): V;
    // TS method: compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, value: V): V;
    // TS method: applyUpdate(value: V | undefined, update: V): ApplyUpdateResult<V>;
};

// 对位 editorOptions.ts :1140 type PossibleKeyName0
using PossibleKeyName0 = std::any;

// 对位 editorOptions.ts :1144 type PossibleKeyName
using PossibleKeyName = std::any;

// 对位 editorOptions.ts :1174 class ApplyUpdateResult
class ApplyUpdateResult
{
public:
    std::any newValue{};
    bool didChange{};
    ApplyUpdateResult() = default;
};

// 对位 editorOptions.ts :1181 function applyUpdate
inline std::any applyUpdate() { return {}; }

// 对位 editorOptions.ts :1229 class SimpleEditorOption
class SimpleEditorOption
{
public:
    std::any id{};
    std::any name{};
    std::any defaultValue{};
    std::any schema{};
    SimpleEditorOption() = default;
    // TS method: public applyUpdate(value: V | undefined, update: V): ApplyUpdateResult<V> {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, value: V): V {
};

// 对位 editorOptions.ts :1257 function boolean
inline bool boolean() { return {}; }

// 对位 editorOptions.ts :1268 class EditorBooleanOption
class EditorBooleanOption
{
public:
    EditorBooleanOption() = default;
    // TS method: if (typeof schema !== 'undefined') {
    // TS method: super(id, name, defaultValue, schema);
};

// 对位 editorOptions.ts :1286 function clampedInt
inline std::any clampedInt() { return {}; }

// 对位 editorOptions.ts :1299 class EditorIntOption
class EditorIntOption
{
public:
    double minimum{};
    double maximum{};
    // TS method: public static clampedInt<T>(value: unknown, defaultValue: T, minimum: number, maximum: number): number | T {
    EditorIntOption() = default;
    // TS method: if (typeof schema !== 'undefined') {
    // TS method: super(id, name, defaultValue, schema);
};

// 对位 editorOptions.ts :1327 function clampedFloat
inline std::any clampedFloat() { return {}; }

// 对位 editorOptions.ts :1335 class EditorFloatOption
class EditorFloatOption
{
public:
    std::any minimum{};
    std::any maximum{};
    std::function<void()> validationFn{};
    // TS method: public static clamp(n: number, min: number, max: number): number {
    // TS method: if (n < min) {
    // TS method: public static float(value: unknown, defaultValue: number): number {
    EditorFloatOption() = default;
    // TS method: super(id, name, defaultValue, schema);
};

// 对位 editorOptions.ts :1380 class EditorStringOption
class EditorStringOption
{
public:
    // TS method: public static string(value: unknown, defaultValue: string): string {
    // TS method: if (typeof value !== 'string') {
    EditorStringOption() = default;
    // TS method: super(id, name, defaultValue, schema);
};

// 对位 editorOptions.ts :1405 function stringSet
inline std::any stringSet() { return {}; }

// 对位 editorOptions.ts :1418 class EditorStringEnumOption
class EditorStringEnumOption
{
public:
    std::vector<std::any> allowedValues{};
    EditorStringEnumOption() = default;
    // TS method: if (typeof schema !== 'undefined') {
    // TS method: super(id, name, defaultValue, schema);
};

// 对位 editorOptions.ts :1437 class EditorEnumOption
class EditorEnumOption
{
public:
    std::vector<std::any> allowedValues{};
    std::function<void()> convert{};
    EditorEnumOption() = default;
    // TS method: if (typeof schema !== 'undefined') {
    // TS method: super(id, name, defaultValue, schema);
    // TS method: public validate(input: unknown): V {
};

// 对位 editorOptions.ts :1468 function _autoIndentFromString
inline std::any autoIndentFromString() { return {}; }

// 对位 editorOptions.ts :1482 class EditorAccessibilitySupport
class EditorAccessibilitySupport : public BaseEditorOption
{
public:
    std::any type{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any default_{};
    std::any tags{};
    std::any description{};
    std::optional<bool> insertSpace;
    std::optional<bool> ignoreEmptyLines;
    std::optional<bool> cursorMoveOnType;
    std::optional<bool> findOnType;
    std::optional<QString> seedSearchStringFromSelection;
    std::optional<QString> autoFindInSelection;
    std::optional<bool> addExtraSpaceOnTop;
    std::optional<bool> globalFindClipboard;
    std::optional<bool> loop;
    std::optional<bool> closeOnResult;
    std::optional<QString> history;
    std::optional<QString> replaceHistory;
    std::any included{};
    std::any anyOf{};
    std::any pixelRatio{};
    std::any fontFamily{};
    std::any fontWeight{};
    std::any fontSize{};
    std::any fontFeatureSettings{};
    std::any fontVariationSettings{};
    std::any lineHeight{};
    std::any letterSpacing{};
    std::any isMonospace{};
    std::any typicalHalfwidthCharacterWidth{};
    std::any typicalFullwidthCharacterWidth{};
    std::any canUseHalfwidthRightwardsArrow{};
    std::any spaceWidth{};
    std::any middotWidth{};
    std::any wsmiddotWidth{};
    std::any maxDigitWidth{};
    std::any minimum{};
    std::any maximum{};
    std::any errorMessage{};
    std::any pattern{};
    std::optional<std::any> multiple;
    std::optional<std::any> multipleDefinitions;
    std::optional<std::any> multipleTypeDefinitions;
    std::optional<std::any> multipleDeclarations;
    std::optional<std::any> multipleImplementations;
    std::optional<std::any> multipleReferences;
    std::optional<std::any> multipleTests;
    std::optional<QString> alternativeDefinitionCommand;
    std::optional<QString> alternativeTypeDefinitionCommand;
    std::optional<QString> alternativeDeclarationCommand;
    std::optional<QString> alternativeImplementationCommand;
    std::optional<QString> alternativeReferenceCommand;
    std::optional<QString> alternativeTestsCommand;
    std::any deprecationMessage{};
    std::optional<QString> enabled;
    std::optional<double> delay;
    std::optional<bool> sticky;
    std::optional<double> hidingDelay;
    std::optional<bool> above;
    std::optional<bool> showLongLineWarning;
    std::any markdownEnumDescriptions{};
    std::any keywords{};
    std::any markdownDescription{};
    std::optional<std::vector<std::any>> allowedOrigins;
    double width{};
    double height{};
    double top{};
    double right{};
    double glyphMarginLeft{};
    double glyphMarginWidth{};
    double glyphMarginDecorationLaneCount{};
    double lineNumbersLeft{};
    double lineNumbersWidth{};
    double decorationsLeft{};
    double decorationsWidth{};
    double contentLeft{};
    double contentWidth{};
    std::any minimap{};
    double viewportColumn{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    double verticalScrollbarWidth{};
    double horizontalScrollbarHeight{};
    std::any overviewRuler{};
    std::any renderMinimap{};
    double minimapLeft{};
    double minimapWidth{};
    bool minimapHeightIsEditorHeight{};
    bool minimapIsSampling{};
    double minimapScale{};
    double minimapLineHeight{};
    double minimapCanvasInnerWidth{};
    double minimapCanvasInnerHeight{};
    double minimapCanvasOuterWidth{};
    double minimapCanvasOuterHeight{};
    std::any memory{};
    double outerWidth{};
    double outerHeight{};
    bool isDominatedByLongLines{};
    double viewLineCount{};
    double lineNumbersDigitCount{};
    bool glyphMargin{};
    std::any lineDecorationsWidth{};
    bool folding{};
    std::any scrollbar{};
    std::any lineNumbers{};
    double lineNumbersMinChars{};
    bool scrollBeyondLastLine{};
    QString wordWrap{};
    double wordWrapColumn{};
    bool wordWrapMinified{};
    std::any accessibilitySupport{};
    double paddingTop{};
    double paddingBottom{};
    double remainingWidth{};
    std::optional<double> maxLineCount;
    std::optional<QString> defaultModel;
    std::optional<bool> scrollWithEditor;
    std::optional<bool> padding;
    std::optional<double> maximumLength;
    std::optional<QString> autohide;
    std::optional<QString> side;
    std::optional<QString> size;
    std::optional<QString> showSlider;
    std::optional<bool> renderCharacters;
    std::optional<double> maxColumn;
    std::optional<double> scale;
    std::optional<bool> showRegionSectionHeaders;
    std::optional<bool> showMarkSectionHeaders;
    std::optional<QString> markSectionHeaderRegex;
    std::optional<double> sectionHeaderFontSize;
    std::optional<double> sectionHeaderLetterSpacing;
    std::optional<double> bottom;
    std::optional<bool> cycle;
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
    std::any additionalProperties{};
    std::any properties{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any lightbulb{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollBeyondLastColumn{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    EditorAccessibilitySupport() = default;
    // TS method: super(
    // TS method: public validate(input: unknown): AccessibilitySupport {
    // TS method: switch (input) {
    // TS method: if (value === AccessibilitySupport.Unknown) {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: string): string {
    // TS method: for (const value of input.allowedOrigins) {
    // TS method: public static computeContainedMinimapLineCount(input: {
    // TS method: private static _computeMinimapScale(configuredScale: number, pixelRatio: number): number {
    // TS method: private static _computeMinimapLayout(input: IMinimapLayoutInput, memory: ComputeOptionsMemory): EditorMinimapLayoutInfo {
    // TS method: public static computeLayout(options: IComputedEditorOptions, env: EditorLayoutInfoComputerEnv): EditorLayoutInfo {
    // TS method: return (platform.isMacintosh ? 'metaKey' : 'ctrlKey');
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :1527 interface IEditorCommentsOptions
struct IEditorCommentsOptions
{
    std::optional<bool> insertSpace;
    std::optional<bool> ignoreEmptyLines;
};

// 对位 editorOptions.ts :1543 type EditorCommentsOptions
using EditorCommentsOptions = std::any;

// 对位 editorOptions.ts :1545 class EditorComments
class EditorComments : public BaseEditorOption
{
public:
    std::any insertSpace{};
    std::any ignoreEmptyLines{};
    std::any type{};
    std::any default_{};
    std::any description{};
    EditorComments() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorCommentsOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :1618 function cursorBlinkingStyleFromString
inline std::any cursorBlinkingStyleFromString() { return {}; }

// 对位 editorOptions.ts :1665 function cursorStyleToString
inline QString cursorStyleToString() { return {}; }

// 对位 editorOptions.ts :1679 function cursorStyleFromString
inline std::any cursorStyleFromString() { return {}; }

// 对位 editorOptions.ts :1694 class EditorClassName
class EditorClassName : public ComputedEditorOption
{
public:
    EditorClassName() = default;
    // TS method: super(EditorOption.editorClassName, '');
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: string): string {
    // TS method: if (options.get(EditorOption.extraEditorClassName)) {
};

// 对位 editorOptions.ts :1730 class EditorEmptySelectionClipboard
class EditorEmptySelectionClipboard
{
public:
    EditorEmptySelectionClipboard() = default;
    // TS method: super(
};

// 对位 editorOptions.ts :1751 interface IEditorFindOptions
struct IEditorFindOptions
{
    std::optional<bool> cursorMoveOnType;
    std::optional<bool> findOnType;
    std::optional<QString> seedSearchStringFromSelection;
    std::optional<QString> autoFindInSelection;
    std::optional<bool> addExtraSpaceOnTop;
    std::optional<bool> globalFindClipboard;
    std::optional<bool> loop;
    std::optional<bool> closeOnResult;
    std::optional<QString> history;
    std::optional<QString> replaceHistory;
};

// 对位 editorOptions.ts :1800 type EditorFindOptions
using EditorFindOptions = std::any;

// 对位 editorOptions.ts :1802 class EditorFind
class EditorFind : public BaseEditorOption
{
public:
    std::any cursorMoveOnType{};
    std::any findOnType{};
    std::any seedSearchStringFromSelection{};
    std::any autoFindInSelection{};
    std::any globalFindClipboard{};
    std::any addExtraSpaceOnTop{};
    std::any loop{};
    std::any closeOnResult{};
    std::any history{};
    std::any replaceHistory{};
    std::any type{};
    std::any default_{};
    std::any description{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any included{};
    EditorFind() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorFindOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :1928 class EditorFontLigatures
class EditorFontLigatures : public BaseEditorOption
{
public:
    std::any anyOf{};
    std::any type{};
    std::any description{};
    std::any default_{};
    EditorFontLigatures() = default;
    // TS method: super(
    // TS method: public validate(input: unknown): string {
    // TS method: if (typeof input === 'undefined') {
};

// 对位 editorOptions.ts :1980 class EditorFontVariations
class EditorFontVariations : public BaseEditorOption
{
public:
    std::any anyOf{};
    std::any type{};
    std::any description{};
    std::any default_{};
    std::any pixelRatio{};
    std::any fontFamily{};
    std::any fontWeight{};
    std::any fontSize{};
    std::any fontFeatureSettings{};
    std::any fontVariationSettings{};
    std::any lineHeight{};
    std::any letterSpacing{};
    std::any isMonospace{};
    std::any typicalHalfwidthCharacterWidth{};
    std::any typicalFullwidthCharacterWidth{};
    std::any canUseHalfwidthRightwardsArrow{};
    std::any spaceWidth{};
    std::any middotWidth{};
    std::any wsmiddotWidth{};
    std::any maxDigitWidth{};
    std::any minimum{};
    std::any maximum{};
    std::any errorMessage{};
    std::any pattern{};
    std::any enum_{};
    std::optional<std::any> multiple;
    std::optional<std::any> multipleDefinitions;
    std::optional<std::any> multipleTypeDefinitions;
    std::optional<std::any> multipleDeclarations;
    std::optional<std::any> multipleImplementations;
    std::optional<std::any> multipleReferences;
    std::optional<std::any> multipleTests;
    std::optional<QString> alternativeDefinitionCommand;
    std::optional<QString> alternativeTypeDefinitionCommand;
    std::optional<QString> alternativeDeclarationCommand;
    std::optional<QString> alternativeImplementationCommand;
    std::optional<QString> alternativeReferenceCommand;
    std::optional<QString> alternativeTestsCommand;
    std::any enumDescriptions{};
    std::any deprecationMessage{};
    std::optional<QString> enabled;
    std::optional<double> delay;
    std::optional<bool> sticky;
    std::optional<double> hidingDelay;
    std::optional<bool> above;
    std::optional<bool> showLongLineWarning;
    std::any markdownEnumDescriptions{};
    std::any keywords{};
    std::any markdownDescription{};
    std::optional<std::vector<std::any>> allowedOrigins;
    double width{};
    double height{};
    double top{};
    double right{};
    double glyphMarginLeft{};
    double glyphMarginWidth{};
    double glyphMarginDecorationLaneCount{};
    double lineNumbersLeft{};
    double lineNumbersWidth{};
    double decorationsLeft{};
    double decorationsWidth{};
    double contentLeft{};
    double contentWidth{};
    std::any minimap{};
    double viewportColumn{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    double verticalScrollbarWidth{};
    double horizontalScrollbarHeight{};
    std::any overviewRuler{};
    std::any renderMinimap{};
    double minimapLeft{};
    double minimapWidth{};
    bool minimapHeightIsEditorHeight{};
    bool minimapIsSampling{};
    double minimapScale{};
    double minimapLineHeight{};
    double minimapCanvasInnerWidth{};
    double minimapCanvasInnerHeight{};
    double minimapCanvasOuterWidth{};
    double minimapCanvasOuterHeight{};
    std::any memory{};
    double outerWidth{};
    double outerHeight{};
    bool isDominatedByLongLines{};
    double viewLineCount{};
    double lineNumbersDigitCount{};
    bool glyphMargin{};
    std::any lineDecorationsWidth{};
    bool folding{};
    std::any scrollbar{};
    std::any lineNumbers{};
    double lineNumbersMinChars{};
    bool scrollBeyondLastLine{};
    QString wordWrap{};
    double wordWrapColumn{};
    bool wordWrapMinified{};
    std::any accessibilitySupport{};
    double paddingTop{};
    double paddingBottom{};
    double remainingWidth{};
    std::optional<double> maxLineCount;
    std::optional<QString> defaultModel;
    std::optional<bool> scrollWithEditor;
    std::optional<bool> padding;
    std::optional<double> maximumLength;
    std::optional<QString> autohide;
    std::optional<QString> side;
    std::optional<QString> size;
    std::optional<QString> showSlider;
    std::optional<bool> renderCharacters;
    std::optional<double> maxColumn;
    std::optional<double> scale;
    std::optional<bool> showRegionSectionHeaders;
    std::optional<bool> showMarkSectionHeaders;
    std::optional<QString> markSectionHeaderRegex;
    std::optional<double> sectionHeaderFontSize;
    std::optional<double> sectionHeaderLetterSpacing;
    std::optional<double> bottom;
    std::optional<bool> cycle;
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
    std::any additionalProperties{};
    std::any properties{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any tags{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any lightbulb{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollBeyondLastColumn{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    EditorFontVariations() = default;
    // TS method: super(
    // TS method: public validate(input: unknown): string {
    // TS method: if (typeof input === 'undefined') {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: FontInfo): FontInfo {
    // TS method: for (const value of input.allowedOrigins) {
    // TS method: public static computeContainedMinimapLineCount(input: {
    // TS method: private static _computeMinimapScale(configuredScale: number, pixelRatio: number): number {
    // TS method: private static _computeMinimapLayout(input: IMinimapLayoutInput, memory: ComputeOptionsMemory): EditorMinimapLayoutInfo {
    // TS method: public static computeLayout(options: IComputedEditorOptions, env: EditorLayoutInfoComputerEnv): EditorLayoutInfo {
    // TS method: return (platform.isMacintosh ? 'metaKey' : 'ctrlKey');
    // TS method: switch (visibility) {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :2037 class EditorFontInfo
class EditorFontInfo : public ComputedEditorOption
{
public:
    std::any pixelRatio{};
    std::any fontFamily{};
    std::any fontWeight{};
    std::any fontSize{};
    std::any fontFeatureSettings{};
    std::any fontVariationSettings{};
    std::any lineHeight{};
    std::any letterSpacing{};
    std::any isMonospace{};
    std::any typicalHalfwidthCharacterWidth{};
    std::any typicalFullwidthCharacterWidth{};
    std::any canUseHalfwidthRightwardsArrow{};
    std::any spaceWidth{};
    std::any middotWidth{};
    std::any wsmiddotWidth{};
    std::any maxDigitWidth{};
    EditorFontInfo() = default;
    // TS method: super(EditorOption.fontInfo, new FontInfo({
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: FontInfo): FontInfo {
};

// 对位 editorOptions.ts :2069 class EffectiveCursorStyle
class EffectiveCursorStyle : public ComputedEditorOption
{
public:
    EffectiveCursorStyle() = default;
    // TS method: super(EditorOption.effectiveCursorStyle, TextEditorCursorStyle.Line);
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: TextEditorCursorStyle): TextEditorCursorStyle {
};

// 对位 editorOptions.ts :2086 class EffectiveEditContextEnabled
class EffectiveEditContextEnabled : public ComputedEditorOption
{
public:
    EffectiveEditContextEnabled() = default;
    // TS method: super(EditorOption.effectiveEditContext, false);
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions): boolean {
};

// 对位 editorOptions.ts :2101 class EffectiveAllowVariableFonts
class EffectiveAllowVariableFonts : public ComputedEditorOption
{
public:
    EffectiveAllowVariableFonts() = default;
    // TS method: super(EditorOption.effectiveAllowVariableFonts, false);
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions): boolean {
    // TS method: if (accessibilitySupport === AccessibilitySupport.Enabled) {
};

// 对位 editorOptions.ts :2121 class EffectiveFullwidthCharacterWidth
class EffectiveFullwidthCharacterWidth : public ComputedEditorOption
{
public:
    EffectiveFullwidthCharacterWidth() = default;
    // TS method: super(EditorOption.effectiveFullwidthCharacterWidth, 'font');
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions): 'font' | 'twoCells' {
    // TS method: if (options.get(EditorOption.fullwidthCharacterWidth) === 'twoCells' && env.fontInfo.isMonospace) {
};

// 对位 editorOptions.ts :2139 class EditorFontSize
class EditorFontSize
{
public:
    std::any type{};
    std::any minimum{};
    std::any maximum{};
    std::any default_{};
    std::any description{};
    std::any anyOf{};
    std::any errorMessage{};
    std::any pattern{};
    std::any enum_{};
    std::optional<std::any> multiple;
    std::optional<std::any> multipleDefinitions;
    std::optional<std::any> multipleTypeDefinitions;
    std::optional<std::any> multipleDeclarations;
    std::optional<std::any> multipleImplementations;
    std::optional<std::any> multipleReferences;
    std::optional<std::any> multipleTests;
    std::optional<QString> alternativeDefinitionCommand;
    std::optional<QString> alternativeTypeDefinitionCommand;
    std::optional<QString> alternativeDeclarationCommand;
    std::optional<QString> alternativeImplementationCommand;
    std::optional<QString> alternativeReferenceCommand;
    std::optional<QString> alternativeTestsCommand;
    std::any enumDescriptions{};
    std::any deprecationMessage{};
    std::optional<QString> enabled;
    std::optional<double> delay;
    std::optional<bool> sticky;
    std::optional<double> hidingDelay;
    std::optional<bool> above;
    std::optional<bool> showLongLineWarning;
    std::any markdownEnumDescriptions{};
    std::any keywords{};
    std::any markdownDescription{};
    std::optional<std::vector<std::any>> allowedOrigins;
    double width{};
    double height{};
    double top{};
    double right{};
    double glyphMarginLeft{};
    double glyphMarginWidth{};
    double glyphMarginDecorationLaneCount{};
    double lineNumbersLeft{};
    double lineNumbersWidth{};
    double decorationsLeft{};
    double decorationsWidth{};
    double contentLeft{};
    double contentWidth{};
    std::any minimap{};
    double viewportColumn{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    double verticalScrollbarWidth{};
    double horizontalScrollbarHeight{};
    std::any overviewRuler{};
    std::any renderMinimap{};
    double minimapLeft{};
    double minimapWidth{};
    bool minimapHeightIsEditorHeight{};
    bool minimapIsSampling{};
    double minimapScale{};
    double minimapLineHeight{};
    double minimapCanvasInnerWidth{};
    double minimapCanvasInnerHeight{};
    double minimapCanvasOuterWidth{};
    double minimapCanvasOuterHeight{};
    std::any memory{};
    double outerWidth{};
    double outerHeight{};
    bool isDominatedByLongLines{};
    double lineHeight{};
    double viewLineCount{};
    double lineNumbersDigitCount{};
    double typicalHalfwidthCharacterWidth{};
    double maxDigitWidth{};
    double pixelRatio{};
    bool glyphMargin{};
    std::any lineDecorationsWidth{};
    bool folding{};
    std::any scrollbar{};
    std::any lineNumbers{};
    double lineNumbersMinChars{};
    bool scrollBeyondLastLine{};
    QString wordWrap{};
    double wordWrapColumn{};
    bool wordWrapMinified{};
    std::any accessibilitySupport{};
    double paddingTop{};
    double paddingBottom{};
    double remainingWidth{};
    std::optional<double> maxLineCount;
    std::optional<QString> defaultModel;
    std::optional<bool> scrollWithEditor;
    std::optional<double> fontSize;
    std::optional<QString> fontFamily;
    std::optional<bool> padding;
    std::optional<double> maximumLength;
    std::optional<QString> autohide;
    std::optional<QString> side;
    std::optional<QString> size;
    std::optional<QString> showSlider;
    std::optional<bool> renderCharacters;
    std::optional<double> maxColumn;
    std::optional<double> scale;
    std::optional<bool> showRegionSectionHeaders;
    std::optional<bool> showMarkSectionHeaders;
    std::optional<QString> markSectionHeaderRegex;
    std::optional<double> sectionHeaderFontSize;
    std::optional<double> sectionHeaderLetterSpacing;
    std::optional<double> bottom;
    std::optional<bool> cycle;
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
    std::any additionalProperties{};
    std::any properties{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any tags{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollBeyondLastColumn{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    EditorFontSize() = default;
    // TS method: super(
    // TS method: if (r === 0) {
    // TS method: public validate(input: unknown): string {
    // TS method: for (const value of input.allowedOrigins) {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: EditorLayoutInfo): EditorLayoutInfo {
    // TS method: public static computeContainedMinimapLineCount(input: {
    // TS method: private static _computeMinimapScale(configuredScale: number, pixelRatio: number): number {
    // TS method: private static _computeMinimapLayout(input: IMinimapLayoutInput, memory: ComputeOptionsMemory): EditorMinimapLayoutInfo {
    // TS method: public static computeLayout(options: IComputedEditorOptions, env: EditorLayoutInfoComputerEnv): EditorLayoutInfo {
    // TS method: return (platform.isMacintosh ? 'metaKey' : 'ctrlKey');
    // TS method: switch (visibility) {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :2172 class EditorFontWeight
class EditorFontWeight : public BaseEditorOption
{
public:
    std::any anyOf{};
    std::any type{};
    std::any minimum{};
    std::any maximum{};
    std::any errorMessage{};
    std::any pattern{};
    std::any enum_{};
    std::any default_{};
    std::any description{};
    EditorFontWeight() = default;
    // TS method: super(
    // TS method: public validate(input: unknown): string {
    // TS method: if (input === 'normal' || input === 'bold') {
};

// 对位 editorOptions.ts :2214 type GoToLocationValues
using GoToLocationValues = QString;

// 对位 editorOptions.ts :2219 interface IGotoLocationOptions
struct IGotoLocationOptions
{
    std::optional<std::any> multiple;
    std::optional<std::any> multipleDefinitions;
    std::optional<std::any> multipleTypeDefinitions;
    std::optional<std::any> multipleDeclarations;
    std::optional<std::any> multipleImplementations;
    std::optional<std::any> multipleReferences;
    std::optional<std::any> multipleTests;
    std::optional<QString> alternativeDefinitionCommand;
    std::optional<QString> alternativeTypeDefinitionCommand;
    std::optional<QString> alternativeDeclarationCommand;
    std::optional<QString> alternativeImplementationCommand;
    std::optional<QString> alternativeReferenceCommand;
    std::optional<QString> alternativeTestsCommand;
};

// 对位 editorOptions.ts :2241 type GoToLocationOptions
using GoToLocationOptions = std::any;

// 对位 editorOptions.ts :2243 class EditorGoToLocation
class EditorGoToLocation : public BaseEditorOption
{
public:
    std::any multiple{};
    std::any multipleDefinitions{};
    std::any multipleTypeDefinitions{};
    std::any multipleDeclarations{};
    std::any multipleImplementations{};
    std::any multipleReferences{};
    std::any multipleTests{};
    std::any alternativeDefinitionCommand{};
    std::any alternativeTypeDefinitionCommand{};
    std::any alternativeDeclarationCommand{};
    std::any alternativeImplementationCommand{};
    std::any alternativeReferenceCommand{};
    std::any alternativeTestsCommand{};
    std::any type{};
    std::any enum_{};
    std::any default_{};
    std::any enumDescriptions{};
    std::any deprecationMessage{};
    std::any description{};
    EditorGoToLocation() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): GoToLocationOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :2362 interface IEditorHoverOptions
struct IEditorHoverOptions
{
    std::optional<QString> enabled;
    std::optional<double> delay;
    std::optional<bool> sticky;
    std::optional<double> hidingDelay;
    std::optional<bool> above;
    std::optional<bool> showLongLineWarning;
};

// 对位 editorOptions.ts :2398 type EditorHoverOptions
using EditorHoverOptions = std::any;

// 对位 editorOptions.ts :2400 class EditorHover
class EditorHover : public BaseEditorOption
{
public:
    std::any enabled{};
    std::any delay{};
    std::any hidingDelay{};
    std::any sticky{};
    std::any above{};
    std::any showLongLineWarning{};
    std::any type{};
    std::any enum_{};
    std::any default_{};
    std::any markdownEnumDescriptions{};
    std::any description{};
    std::any keywords{};
    std::any minimum{};
    std::any maximum{};
    std::any markdownDescription{};
    EditorHover() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorHoverOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :2481 interface IEditorMarkdownImagesOptions
struct IEditorMarkdownImagesOptions
{
    std::optional<std::vector<std::any>> allowedOrigins;
};

// 对位 editorOptions.ts :2495 type EditorMarkdownImagesOptions
using EditorMarkdownImagesOptions = std::any;

// 对位 editorOptions.ts :2501 function getUrlOrigin
inline std::any getUrlOrigin() { return {}; }

// 对位 editorOptions.ts :2513 function isMarkdownImageAllowed
inline bool isMarkdownImageAllowed() { return {}; }

// 对位 editorOptions.ts :2521 class EditorMarkdownImages
class EditorMarkdownImages : public BaseEditorOption
{
public:
    EditorMarkdownImages() = default;
    // TS method: super(EditorOption.markdownImages, 'markdownImages', { allowedOrigins: true });
    // TS method: public validate(_input: unknown): EditorMarkdownImagesOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
    // TS method: for (const value of input.allowedOrigins) {
};

// 对位 editorOptions.ts :2556 interface OverviewRulerPosition
struct OverviewRulerPosition
{
    double width;
    double height;
    double top;
    double right;
};

// 对位 editorOptions.ts :2584 interface EditorLayoutInfo
struct EditorLayoutInfo
{
    double width;
    double height;
    double glyphMarginLeft;
    double glyphMarginWidth;
    double glyphMarginDecorationLaneCount;
    double lineNumbersLeft;
    double lineNumbersWidth;
    double decorationsLeft;
    double decorationsWidth;
    double contentLeft;
    double contentWidth;
    std::any minimap;
    double viewportColumn;
    bool isWordWrapMinified;
    bool isViewportWrapping;
    double wrappingColumn;
    double verticalScrollbarWidth;
    double horizontalScrollbarHeight;
    std::any overviewRuler;
};

// 对位 editorOptions.ts :2668 interface EditorMinimapLayoutInfo
struct EditorMinimapLayoutInfo
{
    std::any renderMinimap;
    double minimapLeft;
    double minimapWidth;
    bool minimapHeightIsEditorHeight;
    bool minimapIsSampling;
    double minimapScale;
    double minimapLineHeight;
    double minimapCanvasInnerWidth;
    double minimapCanvasInnerHeight;
    double minimapCanvasOuterWidth;
    double minimapCanvasOuterHeight;
};

// 对位 editorOptions.ts :2685 interface EditorLayoutInfoComputerEnv
struct EditorLayoutInfoComputerEnv
{
    std::any memory;
    double outerWidth;
    double outerHeight;
    bool isDominatedByLongLines;
    double lineHeight;
    double viewLineCount;
    double lineNumbersDigitCount;
    double typicalHalfwidthCharacterWidth;
    double maxDigitWidth;
    double pixelRatio;
    double glyphMarginDecorationLaneCount;
};

// 对位 editorOptions.ts :2702 interface IEditorLayoutComputerInput
struct IEditorLayoutComputerInput
{
    double outerWidth;
    double outerHeight;
    bool isDominatedByLongLines;
    double lineHeight;
    double lineNumbersDigitCount;
    double typicalHalfwidthCharacterWidth;
    double maxDigitWidth;
    double pixelRatio;
    bool glyphMargin;
    std::any lineDecorationsWidth;
    bool folding;
    std::any minimap;
    std::any scrollbar;
    std::any lineNumbers;
    double lineNumbersMinChars;
    bool scrollBeyondLastLine;
    QString wordWrap;
    double wordWrapColumn;
    bool wordWrapMinified;
    std::any accessibilitySupport;
};

// 对位 editorOptions.ts :2728 interface IMinimapLayoutInput
struct IMinimapLayoutInput
{
    double outerWidth;
    double outerHeight;
    double lineHeight;
    double typicalHalfwidthCharacterWidth;
    double pixelRatio;
    bool scrollBeyondLastLine;
    double paddingTop;
    double paddingBottom;
    std::any minimap;
    double verticalScrollbarWidth;
    double viewLineCount;
    double remainingWidth;
    bool isViewportWrapping;
};

// 对位 editorOptions.ts :2747 class EditorLayoutInfoComputer
class EditorLayoutInfoComputer : public ComputedEditorOption
{
public:
    std::any width{};
    std::any height{};
    std::any glyphMarginLeft{};
    std::any glyphMarginWidth{};
    std::any glyphMarginDecorationLaneCount{};
    std::any lineNumbersLeft{};
    std::any lineNumbersWidth{};
    std::any decorationsLeft{};
    std::any decorationsWidth{};
    std::any contentLeft{};
    std::any contentWidth{};
    std::any minimap{};
    std::any renderMinimap{};
    std::any minimapLeft{};
    std::any minimapWidth{};
    std::any minimapHeightIsEditorHeight{};
    std::any minimapIsSampling{};
    std::any minimapScale{};
    std::any minimapLineHeight{};
    std::any minimapCanvasInnerWidth{};
    std::any minimapCanvasInnerHeight{};
    std::any minimapCanvasOuterWidth{};
    std::any minimapCanvasOuterHeight{};
    std::any viewportColumn{};
    std::any isWordWrapMinified{};
    std::any isViewportWrapping{};
    std::any wrappingColumn{};
    std::any verticalScrollbarWidth{};
    std::any horizontalScrollbarHeight{};
    std::any overviewRuler{};
    std::any top{};
    std::any right{};
    std::any memory{};
    std::any outerWidth{};
    std::any outerHeight{};
    std::any isDominatedByLongLines{};
    std::any lineHeight{};
    std::any viewLineCount{};
    std::any lineNumbersDigitCount{};
    std::any typicalHalfwidthCharacterWidth{};
    std::any maxDigitWidth{};
    std::any pixelRatio{};
    bool scrollBeyondLastLine{};
    double paddingTop{};
    double paddingBottom{};
    std::any remainingWidth{};
    std::any enumDescriptions{};
    std::any type{};
    std::any enum_{};
    std::any default_{};
    std::any description{};
    std::optional<std::any> enabled;
    std::optional<double> maxLineCount;
    std::optional<QString> defaultModel;
    std::optional<bool> scrollWithEditor;
    std::any minimum{};
    std::any maximum{};
    std::optional<double> fontSize;
    std::optional<QString> fontFamily;
    std::optional<bool> padding;
    std::optional<double> maximumLength;
    std::any markdownEnumDescriptions{};
    std::any markdownDescription{};
    std::optional<QString> autohide;
    std::optional<QString> side;
    std::optional<QString> size;
    std::optional<QString> showSlider;
    std::optional<bool> renderCharacters;
    std::optional<double> maxColumn;
    std::optional<double> scale;
    std::optional<bool> showRegionSectionHeaders;
    std::optional<bool> showMarkSectionHeaders;
    std::optional<QString> markSectionHeaderRegex;
    std::optional<double> sectionHeaderFontSize;
    std::optional<double> sectionHeaderLetterSpacing;
    std::optional<double> bottom;
    std::optional<bool> cycle;
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
    std::any anyOf{};
    std::any additionalProperties{};
    std::any properties{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any tags{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::any deprecationMessage{};
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    EditorLayoutInfoComputer() = default;
    // TS method: super(EditorOption.layoutInfo, {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: EditorLayoutInfo): EditorLayoutInfo {
    // TS method: public static computeContainedMinimapLineCount(input: {
    // TS method: if (input.scrollBeyondLastLine) {
    // TS method: private static _computeMinimapScale(configuredScale: number, pixelRatio: number): number {
    // TS method: private static _computeMinimapLayout(input: IMinimapLayoutInput, memory: ComputeOptionsMemory): EditorMinimapLayoutInfo {
    // TS method: public static computeLayout(options: IComputedEditorOptions, env: EditorLayoutInfoComputerEnv): EditorLayoutInfo {
    // TS method: public validate(input: unknown): 'simple' | 'advanced' {
    // TS method: return (platform.isMacintosh ? 'metaKey' : 'ctrlKey');
    // TS method: for (const _element of input) {
    // TS method: switch (visibility) {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :3168 class WrappingStrategy
class WrappingStrategy : public BaseEditorOption
{
public:
    std::any enumDescriptions{};
    std::any type{};
    std::any enum_{};
    std::any default_{};
    std::any description{};
    std::optional<std::any> enabled;
    std::optional<double> maxLineCount;
    std::optional<QString> defaultModel;
    std::optional<bool> scrollWithEditor;
    std::any minimum{};
    std::any maximum{};
    std::optional<double> fontSize;
    std::optional<QString> fontFamily;
    std::optional<bool> padding;
    std::optional<double> maximumLength;
    std::any markdownEnumDescriptions{};
    std::any markdownDescription{};
    std::optional<QString> autohide;
    std::optional<QString> side;
    std::optional<QString> size;
    std::optional<QString> showSlider;
    std::optional<bool> renderCharacters;
    std::optional<double> maxColumn;
    std::optional<double> scale;
    std::optional<bool> showRegionSectionHeaders;
    std::optional<bool> showMarkSectionHeaders;
    std::optional<QString> markSectionHeaderRegex;
    std::optional<double> sectionHeaderFontSize;
    std::optional<double> sectionHeaderLetterSpacing;
    std::optional<double> top;
    std::optional<double> bottom;
    std::optional<bool> cycle;
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
    std::any anyOf{};
    std::any additionalProperties{};
    std::any properties{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any tags{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::any deprecationMessage{};
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    bool isDominatedByLongLines{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineHeight{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any minimap{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollBeyondLastLine{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any pixelRatio{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    WrappingStrategy() = default;
    // TS method: super(EditorOption.wrappingStrategy, 'wrappingStrategy', 'simple',
    // TS method: public validate(input: unknown): 'simple' | 'advanced' {
    // TS method: if (accessibilitySupport === AccessibilitySupport.Enabled) {
    // TS method: return (platform.isMacintosh ? 'metaKey' : 'ctrlKey');
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: number): number {
    // TS method: for (const _element of input) {
    // TS method: switch (visibility) {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :3214 interface IEditorLightbulbOptions
struct IEditorLightbulbOptions
{
    std::optional<std::any> enabled;
};

// 对位 editorOptions.ts :3228 type EditorLightbulbOptions
using EditorLightbulbOptions = std::any;

// 对位 editorOptions.ts :3230 class EditorLightbulb
class EditorLightbulb : public BaseEditorOption
{
public:
    std::any type{};
    std::any enum_{};
    std::any default_{};
    std::any enumDescriptions{};
    std::any description{};
    std::any enabled{};
    EditorLightbulb() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorLightbulbOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :3267 interface IEditorStickyScrollOptions
struct IEditorStickyScrollOptions
{
    std::optional<bool> enabled;
    std::optional<double> maxLineCount;
    std::optional<QString> defaultModel;
    std::optional<bool> scrollWithEditor;
};

// 对位 editorOptions.ts :3289 type EditorStickyScrollOptions
using EditorStickyScrollOptions = std::any;

// 对位 editorOptions.ts :3291 class EditorStickyScroll
class EditorStickyScroll : public BaseEditorOption
{
public:
    std::any type{};
    std::any default_{};
    std::any description{};
    std::any minimum{};
    std::any maximum{};
    std::any enum_{};
    std::any enabled{};
    std::any maxLineCount{};
    std::any defaultModel{};
    std::any scrollWithEditor{};
    EditorStickyScroll() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorStickyScrollOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :3346 interface IEditorInlayHintsOptions
struct IEditorInlayHintsOptions
{
    std::optional<QString> enabled;
    std::optional<double> fontSize;
    std::optional<QString> fontFamily;
    std::optional<bool> padding;
    std::optional<double> maximumLength;
};

// 对位 editorOptions.ts :3381 type EditorInlayHintsOptions
using EditorInlayHintsOptions = std::any;

// 对位 editorOptions.ts :3383 class EditorInlayHints
class EditorInlayHints : public BaseEditorOption
{
public:
    std::any type{};
    std::any default_{};
    std::any description{};
    std::any enum_{};
    std::any markdownEnumDescriptions{};
    std::any markdownDescription{};
    std::any enabled{};
    std::any fontSize{};
    std::any fontFamily{};
    std::any padding{};
    std::any maximumLength{};
    EditorInlayHints() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorInlayHintsOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :3448 class EditorLineDecorationsWidth
class EditorLineDecorationsWidth : public BaseEditorOption
{
public:
    std::optional<bool> enabled;
    std::optional<QString> autohide;
    std::optional<QString> side;
    std::optional<QString> size;
    std::optional<QString> showSlider;
    std::optional<bool> renderCharacters;
    std::optional<double> maxColumn;
    std::optional<double> scale;
    std::optional<bool> showRegionSectionHeaders;
    std::optional<bool> showMarkSectionHeaders;
    std::optional<QString> markSectionHeaderRegex;
    std::optional<double> sectionHeaderFontSize;
    std::optional<double> sectionHeaderLetterSpacing;
    std::any type{};
    std::any default_{};
    std::any description{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any minimum{};
    std::any maximum{};
    std::optional<double> top;
    std::optional<double> bottom;
    std::optional<bool> cycle;
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
    std::any anyOf{};
    std::any additionalProperties{};
    std::any properties{};
    std::any markdownDescription{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> fontFamily;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any tags{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::any deprecationMessage{};
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    bool isDominatedByLongLines{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any markdownEnumDescriptions{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontSize{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineHeight{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any minimap{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any padding{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollBeyondLastLine{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any pixelRatio{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    EditorLineDecorationsWidth() = default;
    // TS method: super(EditorOption.lineDecorationsWidth, 'lineDecorationsWidth', 10);
    // TS method: public validate(input: unknown): number {
    // TS method: if (typeof input === 'string' && /^\d+(\.\d+)?ch$/.test(input)) {
    // TS method: return (platform.isMacintosh ? 'metaKey' : 'ctrlKey');
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: number): number {
    // TS method: for (const _element of input) {
    // TS method: switch (visibility) {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :3477 class EditorLineHeight
class EditorLineHeight
{
public:
    std::optional<bool> enabled;
    std::optional<QString> autohide;
    std::optional<QString> side;
    std::optional<QString> size;
    std::optional<QString> showSlider;
    std::optional<bool> renderCharacters;
    std::optional<double> maxColumn;
    std::optional<double> scale;
    std::optional<bool> showRegionSectionHeaders;
    std::optional<bool> showMarkSectionHeaders;
    std::optional<QString> markSectionHeaderRegex;
    std::optional<double> sectionHeaderFontSize;
    std::optional<double> sectionHeaderLetterSpacing;
    std::any type{};
    std::any default_{};
    std::any description{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any minimum{};
    std::any maximum{};
    std::optional<double> top;
    std::optional<double> bottom;
    std::optional<bool> cycle;
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
    std::any anyOf{};
    std::any additionalProperties{};
    std::any properties{};
    std::any markdownDescription{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> fontFamily;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any tags{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::any deprecationMessage{};
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    bool isDominatedByLongLines{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any markdownEnumDescriptions{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontSize{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineHeight{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any minimap{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any padding{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollBeyondLastLine{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any pixelRatio{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    EditorLineHeight() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorMinimapOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
    // TS method: return (platform.isMacintosh ? 'metaKey' : 'ctrlKey');
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: number): number {
    // TS method: for (const _element of input) {
    // TS method: switch (visibility) {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :3505 interface IEditorMinimapOptions
struct IEditorMinimapOptions
{
    std::optional<bool> enabled;
    std::optional<QString> autohide;
    std::optional<QString> side;
    std::optional<QString> size;
    std::optional<QString> showSlider;
    std::optional<bool> renderCharacters;
    std::optional<double> maxColumn;
    std::optional<double> scale;
    std::optional<bool> showRegionSectionHeaders;
    std::optional<bool> showMarkSectionHeaders;
    std::optional<QString> markSectionHeaderRegex;
    std::optional<double> sectionHeaderFontSize;
    std::optional<double> sectionHeaderLetterSpacing;
};

// 对位 editorOptions.ts :3576 type EditorMinimapOptions
using EditorMinimapOptions = std::any;

// 对位 editorOptions.ts :3578 class EditorMinimap
class EditorMinimap : public BaseEditorOption
{
public:
    std::any enabled{};
    std::any size{};
    std::any side{};
    std::any showSlider{};
    std::any autohide{};
    std::any renderCharacters{};
    std::any maxColumn{};
    std::any scale{};
    std::any showRegionSectionHeaders{};
    std::any showMarkSectionHeaders{};
    std::any markSectionHeaderRegex{};
    std::any sectionHeaderFontSize{};
    std::any sectionHeaderLetterSpacing{};
    std::any type{};
    std::any default_{};
    std::any description{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any minimum{};
    std::any maximum{};
    std::optional<double> top;
    std::optional<double> bottom;
    std::optional<bool> cycle;
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
    std::any anyOf{};
    std::any additionalProperties{};
    std::any properties{};
    std::any markdownDescription{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> fontFamily;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any tags{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::any deprecationMessage{};
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    bool isDominatedByLongLines{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any markdownEnumDescriptions{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontSize{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineHeight{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any minimap{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any padding{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollBeyondLastLine{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any pixelRatio{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    EditorMinimap() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorMinimapOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
    // TS method: return (platform.isMacintosh ? 'metaKey' : 'ctrlKey');
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: number): number {
    // TS method: for (const _element of input) {
    // TS method: switch (visibility) {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :3723 function _multiCursorModifierFromString
inline QString multiCursorModifierFromString() { return {}; }

// 对位 editorOptions.ts :3737 interface IEditorPaddingOptions
struct IEditorPaddingOptions
{
    std::optional<double> top;
    std::optional<double> bottom;
};

// 对位 editorOptions.ts :3751 type InternalEditorPaddingOptions
using InternalEditorPaddingOptions = std::any;

// 对位 editorOptions.ts :3753 class EditorPadding
class EditorPadding : public BaseEditorOption
{
public:
    std::any type{};
    std::any default_{};
    std::any minimum{};
    std::any maximum{};
    std::any description{};
    std::any top{};
    std::any bottom{};
    EditorPadding() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): InternalEditorPaddingOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :3796 interface IEditorParameterHintOptions
struct IEditorParameterHintOptions
{
    std::optional<bool> enabled;
    std::optional<bool> cycle;
};

// 对位 editorOptions.ts :3812 type InternalParameterHintOptions
using InternalParameterHintOptions = std::any;

// 对位 editorOptions.ts :3814 class EditorParameterHints
class EditorParameterHints : public BaseEditorOption
{
public:
    std::any enabled{};
    std::any cycle{};
    std::any type{};
    std::any default_{};
    std::any description{};
    EditorParameterHints() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): InternalParameterHintOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :3854 class EditorPixelRatio
class EditorPixelRatio : public ComputedEditorOption
{
public:
    EditorPixelRatio() = default;
    // TS method: super(EditorOption.pixelRatio, 1);
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: number): number {
};

// 对位 editorOptions.ts :3869 class PlaceholderOption
class PlaceholderOption : public BaseEditorOption
{
public:
    PlaceholderOption() = default;
    // TS method: super(EditorOption.placeholder, 'placeholder', undefined);
    // TS method: public validate(input: unknown): string | undefined {
    // TS method: if (typeof input === 'undefined') {
};

// 对位 editorOptions.ts :3888 type QuickSuggestionsValue
using QuickSuggestionsValue = QString;

// 对位 editorOptions.ts :3893 interface IQuickSuggestionsOptions
struct IQuickSuggestionsOptions
{
    std::optional<std::any> other;
    std::optional<std::any> comments;
    std::optional<std::any> strings;
};

// 对位 editorOptions.ts :3899 interface InternalQuickSuggestionsOptions
struct InternalQuickSuggestionsOptions
{
    std::any other;
    std::any comments;
    std::any strings;
};

// 对位 editorOptions.ts :3905 class EditorQuickSuggestions
class EditorQuickSuggestions : public BaseEditorOption
{
public:
    std::any other{};
    std::any comments{};
    std::any strings{};
    std::any type{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any anyOf{};
    std::any additionalProperties{};
    std::any properties{};
    std::any default_{};
    std::any description{};
    std::any markdownDescription{};
    std::any experiment{};
    std::any mode{};
    std::any renderType{};
    std::function<void()> renderFn{};
    double column{};
    std::any color{};
    std::any items{};
    std::any format{};
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
    std::any restricted{};
    std::optional<bool> enabled;
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> fontFamily;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any minimum{};
    std::any maximum{};
    std::any tags{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::any deprecationMessage{};
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    bool isDominatedByLongLines{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any markdownEnumDescriptions{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontSize{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineHeight{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any minimap{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any padding{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollBeyondLastLine{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any pixelRatio{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    EditorQuickSuggestions() = default;
    // TS method: super(EditorOption.quickSuggestions, 'quickSuggestions', defaults, {
    // TS method: public validate(input: unknown): InternalQuickSuggestionsOptions {
    // TS method: if (typeof input === 'boolean') {
    // TS method: for (const _element of input) {
    // TS method: switch (visibility) {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: EditorWrappingInfo): EditorWrappingInfo {
};

// 对位 editorOptions.ts :4012 type LineNumbersType
// `'off' | 'on' | 'relative' | 'interval' | RenderLineNumbersType | ((lineNumber: number) => string) | null`
// C++ 承载：四档字符串与函数档是不同类型，联合仍用 std::any（生成器载体不变）。
using LineNumbersType = std::any;

// 对位 editorOptions.ts :4022 interface InternalEditorRenderLineNumbersOptions
struct InternalEditorRenderLineNumbersOptions
{
    RenderLineNumbersType renderType = RenderLineNumbersType::On;
    std::function<QString(int)> renderFn{}; // 基准 renderFn: ((lineNumber: number) => string) | null
};

// 对位 editorOptions.ts :4027 class EditorRenderLineNumbersOption
// extends BaseEditorOption<EditorOption.lineNumbers, LineNumbersType, InternalEditorRenderLineNumbersOptions>
class EditorRenderLineNumbersOption : public BaseEditorOption
{
public:
    // ctor 第四参 schema 的 enum 白名单（:4034）。
    static const QStringList &enumValues();
    // ctor 第三参 defaultValue = { renderType: On, renderFn: null }（:4031）；基类该虚函数返回 std::any，
    // 承载为装箱后的 InternalEditorRenderLineNumbersOptions。
    std::any defaultValue() const override;
    // 对位 :4046 public validate(lineNumbers: unknown)：function → Custom；'interval'/'relative'/'on'
    // 各归其档；其余字符串 → Off；未设置 → defaultValue。
    static InternalEditorRenderLineNumbersOptions validate(const LineNumbersType &lineNumbers);
};

// 对位 editorOptions.ts :4080 function filterValidationDecorations
inline bool filterValidationDecorations() { return {}; }

// 对位 editorOptions.ts :4095 function filterFontDecorations
inline bool filterFontDecorations() { return {}; }

// 对位 editorOptions.ts :4103 interface IRulerOption
struct IRulerOption
{
    double column;
    std::any color;
};

// 对位 editorOptions.ts :4108 class EditorRulers
class EditorRulers : public BaseEditorOption
{
public:
    std::any type{};
    std::any items{};
    std::any anyOf{};
    std::any properties{};
    std::any column{};
    std::any color{};
    std::any description{};
    std::any format{};
    std::any default_{};
    EditorRulers() = default;
    // TS method: super(
    // TS method: public validate(input: unknown): IRulerOption[] {
    // TS method: if (Array.isArray(input)) {
    // TS method: for (const _element of input) {
};

// 对位 editorOptions.ts :4172 class ReadonlyMessage
class ReadonlyMessage : public BaseEditorOption
{
public:
    ReadonlyMessage() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): IMarkdownString | undefined {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :4196 interface IEditorScrollbarOptions
struct IEditorScrollbarOptions
{
    std::optional<double> arrowSize;
    std::optional<QString> vertical;
    std::optional<QString> horizontal;
    std::optional<bool> useShadows;
    std::optional<bool> verticalHasArrows;
    std::optional<bool> horizontalHasArrows;
    std::optional<bool> handleMouseWheel;
    std::optional<bool> alwaysConsumeMouseWheel;
    std::optional<double> horizontalScrollbarSize;
    std::optional<double> verticalScrollbarSize;
    std::optional<double> verticalSliderSize;
    std::optional<double> horizontalSliderSize;
    std::optional<bool> scrollByPage;
    std::optional<bool> ignoreHorizontalScrollbarInContentHeight;
};

// 对位 editorOptions.ts :4277 interface InternalEditorScrollbarOptions
struct InternalEditorScrollbarOptions
{
    double arrowSize;
    std::any vertical;
    std::any horizontal;
    bool useShadows;
    bool verticalHasArrows;
    bool horizontalHasArrows;
    bool handleMouseWheel;
    bool alwaysConsumeMouseWheel;
    double horizontalScrollbarSize;
    double horizontalSliderSize;
    double verticalScrollbarSize;
    double verticalSliderSize;
    bool scrollByPage;
    bool ignoreHorizontalScrollbarInContentHeight;
};

// 对位 editorOptions.ts :4294 function _scrollbarVisibilityFromString
inline std::any scrollbarVisibilityFromString() { return {}; }

// 对位 editorOptions.ts :4305 class EditorScrollbar
class EditorScrollbar : public BaseEditorOption
{
public:
    std::any vertical{};
    std::any horizontal{};
    std::any arrowSize{};
    std::any useShadows{};
    std::any verticalHasArrows{};
    std::any horizontalHasArrows{};
    std::any horizontalScrollbarSize{};
    std::any horizontalSliderSize{};
    std::any verticalScrollbarSize{};
    std::any verticalSliderSize{};
    std::any handleMouseWheel{};
    std::any alwaysConsumeMouseWheel{};
    std::any scrollByPage{};
    std::any ignoreHorizontalScrollbarInContentHeight{};
    std::any type{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any default_{};
    std::any description{};
    EditorScrollbar() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): InternalEditorScrollbarOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :4403 type InUntrustedWorkspace
using InUntrustedWorkspace = std::any;

// 对位 editorOptions.ts :4408 const inUntrustedWorkspace
const QString inUntrustedWorkspace = QStringLiteral("inUntrustedWorkspace");

// 对位 editorOptions.ts :4413 interface IUnicodeHighlightOptions
struct IUnicodeHighlightOptions
{
    std::optional<std::any> nonBasicASCII;
    std::optional<bool> invisibleCharacters;
    std::optional<bool> ambiguousCharacters;
    std::optional<std::any> includeComments;
    std::optional<std::any> includeStrings;
    std::optional<std::map<QString, std::any>> allowedCharacters;
    std::optional<std::map<QString, std::any>> allowedLocales;
};

// 对位 editorOptions.ts :4454 type InternalUnicodeHighlightOptions
using InternalUnicodeHighlightOptions = std::any;

// 对位 editorOptions.ts :4459 const unicodeHighlightConfigKeys
inline const struct
{ // 对位 const 对象 unicodeHighlightConfigKeys 的键集合
    QString allowedCharacters;
    QString invisibleCharacters;
    QString nonBasicASCII;
    QString ambiguousCharacters;
    QString includeComments;
    QString includeStrings;
    QString allowedLocales;
} unicodeHighlightConfigKeys{};

// 对位 editorOptions.ts :4469 class UnicodeHighlight
class UnicodeHighlight : public BaseEditorOption
{
public:
    std::any nonBasicASCII{};
    std::any invisibleCharacters{};
    std::any ambiguousCharacters{};
    std::any includeComments{};
    std::any includeStrings{};
    std::any allowedCharacters{};
    std::any allowedLocales{};
    std::any restricted{};
    std::any type{};
    std::any enum_{};
    std::any default_{};
    std::any description{};
    std::any additionalProperties{};
    std::optional<bool> enabled;
    std::optional<QString> mode;
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> fontFamily;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
    std::any enumDescriptions{};
    std::any minimum{};
    std::any maximum{};
    std::any tags{};
    std::any experiment{};
    std::optional<bool> independentColorPoolPerBracketType;
    std::any markdownDescription{};
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
    std::any deprecationMessage{};
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
    std::any anyOf{};
    std::any items{};
    bool isDominatedByLongLines{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    std::optional<QString> showDropSelector;
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any markdownEnumDescriptions{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any comments{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontSize{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineHeight{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any minimap{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any padding{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollBeyondLastLine{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any pixelRatio{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    UnicodeHighlight() = default;
    // TS method: super(
    // TS method: if (update.allowedCharacters && value) {
    // TS method: public validate(_input: unknown): InternalUnicodeHighlightOptions {
    // TS method: private validateBooleanMap(map: unknown, defaultValue: Record<string, true>): Record<string, true> {
    // TS method: for (const [key, value] of Object.entries(map)) {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
    // TS method: switch (input) {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: EditorWrappingInfo): EditorWrappingInfo {
};

// 对位 editorOptions.ts :4597 interface IInlineSuggestOptions
struct IInlineSuggestOptions
{
    std::optional<bool> enabled;
    std::optional<QString> mode;
    std::optional<QString> showToolbar;
    std::optional<bool> syntaxHighlightingEnabled;
    std::optional<bool> suppressSuggestions;
    std::optional<double> minShowDelay;
    std::optional<bool> suppressInSnippetMode;
    std::optional<bool> keepOnBlur;
    std::optional<std::any> fontFamily;
    std::optional<std::any> edits;
    std::optional<QString> allowCodeShifting;
    std::optional<QString> renderSideBySide;
    std::optional<bool> showCollapsed;
    std::optional<bool> showLongDistanceHint;
    std::optional<double> longDistanceHintContextLineCount;
    std::optional<bool> triggerCommandOnProviderChange;
    std::optional<std::any> experimental;
    std::optional<QString> suppressInlineSuggestions;
    std::optional<bool> emptyResponseInformation;
    std::optional<QString> showOnSuggestConflict;
};

// 对位 editorOptions.ts :4674 type RequiredRecursive
using RequiredRecursive = std::any;

// 对位 editorOptions.ts :4681 type InternalInlineSuggestOptions
using InternalInlineSuggestOptions = std::any;

// 对位 editorOptions.ts :4686 class InlineEditorSuggest
class InlineEditorSuggest : public BaseEditorOption
{
public:
    std::any enabled{};
    std::any mode{};
    std::any showToolbar{};
    std::any suppressSuggestions{};
    std::any keepOnBlur{};
    std::any fontFamily{};
    std::any syntaxHighlightingEnabled{};
    std::any minShowDelay{};
    std::any suppressInSnippetMode{};
    std::any edits{};
    std::any showCollapsed{};
    std::any renderSideBySide{};
    std::any allowCodeShifting{};
    std::any showLongDistanceHint{};
    std::any longDistanceHintContextLineCount{};
    std::any triggerCommandOnProviderChange{};
    std::any experimental{};
    std::any suppressInlineSuggestions{};
    std::any showOnSuggestConflict{};
    std::any emptyResponseInformation{};
    std::any type{};
    std::any default_{};
    std::any description{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any minimum{};
    std::any maximum{};
    std::any tags{};
    std::any experiment{};
    std::any restricted{};
    InlineEditorSuggest() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): InternalInlineSuggestOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
    // TS method: private _validateEdits(_input: unknown): InternalInlineSuggestOptions['edits'] {
    // TS method: private _validateExperimental(_input: unknown): InternalInlineSuggestOptions['experimental'] {
};

// 对位 editorOptions.ts :4896 interface IBracketPairColorizationOptions
struct IBracketPairColorizationOptions
{
    std::optional<bool> enabled;
    std::optional<bool> independentColorPoolPerBracketType;
};

// 对位 editorOptions.ts :4911 type InternalBracketPairColorizationOptions
using InternalBracketPairColorizationOptions = std::any;

// 对位 editorOptions.ts :4916 class BracketPairColorization
class BracketPairColorization : public BaseEditorOption
{
public:
    std::any enabled{};
    std::any independentColorPoolPerBracketType{};
    std::any type{};
    std::any default_{};
    std::any markdownDescription{};
    std::any description{};
    BracketPairColorization() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): InternalBracketPairColorizationOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :4956 interface IGuidesOptions
struct IGuidesOptions
{
    std::optional<std::any> bracketPairs;
    std::optional<std::any> bracketPairsHorizontal;
    std::optional<bool> highlightActiveBracketPair;
    std::optional<bool> indentation;
    std::optional<std::any> highlightActiveIndentation;
};

// 对位 editorOptions.ts :4991 type InternalGuidesOptions
using InternalGuidesOptions = std::any;

// 对位 editorOptions.ts :4996 class GuideOptions
class GuideOptions : public BaseEditorOption
{
public:
    std::any bracketPairs{};
    std::any bracketPairsHorizontal{};
    std::any highlightActiveBracketPair{};
    std::any indentation{};
    std::any highlightActiveIndentation{};
    std::any type{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any default_{};
    std::any description{};
    GuideOptions() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): InternalGuidesOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :5074 function primitiveSet
inline std::any primitiveSet() { return {}; }

// 对位 editorOptions.ts :5089 interface ISuggestOptions
struct ISuggestOptions
{
    std::optional<QString> insertMode;
    std::optional<bool> filterGraceful;
    std::optional<bool> snippetsPreventQuickSuggestions;
    std::optional<bool> localityBonus;
    std::optional<bool> shareSuggestSelections;
    std::optional<QString> selectionMode;
    std::optional<bool> showIcons;
    std::optional<bool> showStatusBar;
    std::optional<bool> preview;
    std::optional<QString> previewMode;
    std::optional<bool> showInlineDetails;
    std::optional<bool> fitWidthToDetails;
    std::optional<bool> showMethods;
    std::optional<bool> showFunctions;
    std::optional<bool> showConstructors;
    std::optional<bool> showDeprecated;
    std::optional<bool> matchOnWordStartOnly;
    std::optional<bool> showFields;
    std::optional<bool> showVariables;
    std::optional<bool> showClasses;
    std::optional<bool> showStructs;
    std::optional<bool> showInterfaces;
    std::optional<bool> showModules;
    std::optional<bool> showProperties;
    std::optional<bool> showEvents;
    std::optional<bool> showOperators;
    std::optional<bool> showUnits;
    std::optional<bool> showValues;
    std::optional<bool> showConstants;
    std::optional<bool> showEnums;
    std::optional<bool> showEnumMembers;
    std::optional<bool> showKeywords;
    std::optional<bool> showWords;
    std::optional<bool> showColors;
    std::optional<bool> showFiles;
    std::optional<bool> showReferences;
    std::optional<bool> showFolders;
    std::optional<bool> showTypeParameters;
    std::optional<bool> showIssues;
    std::optional<bool> showUsers;
    std::optional<bool> showSnippets;
};

// 对位 editorOptions.ts :5261 type InternalSuggestOptions
using InternalSuggestOptions = std::any;

// 对位 editorOptions.ts :5263 class EditorSuggest
class EditorSuggest : public BaseEditorOption
{
public:
    std::any insertMode{};
    std::any filterGraceful{};
    std::any snippetsPreventQuickSuggestions{};
    std::any localityBonus{};
    std::any shareSuggestSelections{};
    std::any selectionMode{};
    std::any showIcons{};
    std::any showStatusBar{};
    std::any preview{};
    std::any previewMode{};
    std::any showInlineDetails{};
    std::any fitWidthToDetails{};
    std::any showMethods{};
    std::any showFunctions{};
    std::any showConstructors{};
    std::any showDeprecated{};
    std::any matchOnWordStartOnly{};
    std::any showFields{};
    std::any showVariables{};
    std::any showClasses{};
    std::any showStructs{};
    std::any showInterfaces{};
    std::any showModules{};
    std::any showProperties{};
    std::any showEvents{};
    std::any showOperators{};
    std::any showUnits{};
    std::any showValues{};
    std::any showConstants{};
    std::any showEnums{};
    std::any showEnumMembers{};
    std::any showKeywords{};
    std::any showWords{};
    std::any showColors{};
    std::any showFiles{};
    std::any showReferences{};
    std::any showFolders{};
    std::any showTypeParameters{};
    std::any showSnippets{};
    std::any showUsers{};
    std::any showIssues{};
    std::any type{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any default_{};
    std::any description{};
    std::any markdownDescription{};
    std::any deprecationMessage{};
    EditorSuggest() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): InternalSuggestOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :5587 interface ISmartSelectOptions
struct ISmartSelectOptions
{
    std::optional<bool> selectLeadingAndTrailingWhitespace;
    std::optional<bool> selectSubwords;
};

// 对位 editorOptions.ts :5595 type SmartSelectOptions
using SmartSelectOptions = std::any;

// 对位 editorOptions.ts :5597 class SmartSelect
class SmartSelect : public BaseEditorOption
{
public:
    std::any selectLeadingAndTrailingWhitespace{};
    std::any selectSubwords{};
    std::any description{};
    std::any default_{};
    std::any type{};
    SmartSelect() = default;
    // TS method: super(
    // TS method: public validate(input: unknown): Readonly<Required<ISmartSelectOptions>> {
    // TS method: if (!input || typeof input !== 'object') {
};

// 对位 editorOptions.ts :5636 class EditorTabFocusMode
class EditorTabFocusMode
{
public:
    EditorTabFocusMode() = default;
    // TS method: super(
};

// 对位 editorOptions.ts :5659 class WordSegmenterLocales
class WordSegmenterLocales : public BaseEditorOption
{
public:
    std::any anyOf{};
    std::any type{};
    std::any items{};
    std::any description{};
    std::any default_{};
    std::any enum_{};
    std::any enumDescriptions{};
    bool isDominatedByLongLines{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    std::optional<bool> enabled;
    std::optional<QString> showDropSelector;
    std::any markdownDescription{};
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any markdownEnumDescriptions{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any tags{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any minimum{};
    std::any maximum{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any comments{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontFamily{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontSize{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineHeight{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any minimap{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any padding{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any experiment{};
    std::any mode{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollBeyondLastLine{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any showDeprecated{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any pixelRatio{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    WordSegmenterLocales() = default;
    // TS method: super(
    // TS method: public validate(input: unknown): string[] {
    // TS method: if (typeof input === 'string') {
    // TS method: for (const locale of input) {
    // TS method: switch (input) {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: EditorWrappingInfo): EditorWrappingInfo {
};

// 对位 editorOptions.ts :5737 class WrappingIndentOption
class WrappingIndentOption : public BaseEditorOption
{
public:
    std::any type{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any description{};
    std::any default_{};
    bool isDominatedByLongLines{};
    bool isWordWrapMinified{};
    bool isViewportWrapping{};
    double wrappingColumn{};
    std::optional<bool> enabled;
    std::optional<QString> showDropSelector;
    std::any markdownDescription{};
    std::optional<QString> showPasteSelector;
    std::any acceptSuggestionOnCommitCharacter{};
    std::any acceptSuggestionOnEnter{};
    std::any markdownEnumDescriptions{};
    std::any accessibilitySupport{};
    std::any accessibilityPageSize{};
    std::any tags{};
    std::any allowOverflow{};
    std::any allowVariableLineHeights{};
    std::any allowVariableFonts{};
    std::any allowVariableFontsInAccessibilityMode{};
    std::any ariaLabel{};
    std::any ariaRequired{};
    std::any screenReaderAnnounceInlineSuggestion{};
    std::any autoClosingBrackets{};
    std::any autoClosingComments{};
    std::any autoClosingDelete{};
    std::any autoClosingOvertype{};
    std::any autoClosingQuotes{};
    std::any autoIndent{};
    std::any autoIndentOnPaste{};
    std::any autoIndentOnPasteWithinString{};
    std::any automaticLayout{};
    std::any autoSurround{};
    std::any bracketPairColorization{};
    std::any bracketPairGuides{};
    std::any stickyTabStops{};
    std::any codeLens{};
    std::any codeLensFontFamily{};
    std::any codeLensFontSize{};
    std::any minimum{};
    std::any maximum{};
    std::any colorDecorators{};
    std::any colorDecoratorActivatedOn{};
    std::any colorDecoratorsLimit{};
    std::any columnSelection{};
    std::any comments{};
    std::any contextmenu{};
    std::any copyWithSyntaxHighlighting{};
    std::any cursorBlinking{};
    std::any cursorSmoothCaretAnimation{};
    std::any cursorStyle{};
    std::any overtypeCursorStyle{};
    std::any cursorSurroundingLines{};
    std::any cursorSurroundingLinesStyle{};
    std::any cursorWidth{};
    std::any cursorHeight{};
    std::any disableLayerHinting{};
    std::any disableMonospaceOptimizations{};
    std::any domReadOnly{};
    std::any doubleClickSelectsBlock{};
    std::any dragAndDrop{};
    std::any emptySelectionClipboard{};
    std::any dropIntoEditor{};
    std::any editContext{};
    std::any included{};
    std::any renderRichScreenReaderContent{};
    std::any stickyScroll{};
    std::any experimentalGpuAcceleration{};
    std::any experimentalWhitespaceRendering{};
    std::any extraEditorClassName{};
    std::any fastScrollSensitivity{};
    std::any find{};
    std::any fixedOverflowWidgets{};
    std::any folding{};
    std::any foldingStrategy{};
    std::any foldingHighlight{};
    std::any foldingImportsByDefault{};
    std::any foldingMaximumRegions{};
    std::any unfoldOnClickAfterEndOfLine{};
    std::any fontFamily{};
    std::any fontInfo{};
    std::any fontLigatures2{};
    std::any fontSize{};
    std::any fontWeight{};
    std::any fontVariations{};
    std::any formatOnPaste{};
    std::any formatOnType{};
    std::any fullwidthCharacterWidth{};
    std::any glyphMargin{};
    std::any gotoLocation{};
    std::any hideCursorInOverviewRuler{};
    std::any hover{};
    std::any inDiffEditor{};
    std::any inertialScroll{};
    std::any letterSpacing{};
    std::any lightbulb{};
    std::any lineDecorationsWidth{};
    std::any lineHeight{};
    std::any lineNumbers{};
    std::any lineNumbersMinChars{};
    std::any linkedEditing{};
    std::any links{};
    std::any markdownImages{};
    std::any matchBrackets{};
    std::any minimap{};
    std::any mouseStyle{};
    std::any mouseWheelScrollSensitivity{};
    std::any mouseWheelZoom{};
    std::any multiCursorMergeOverlapping{};
    std::any multiCursorModifier{};
    std::any key{};
    std::any comment{};
    std::any mouseMiddleClickAction{};
    std::any multiCursorPaste{};
    std::any multiCursorLimit{};
    std::any occurrencesHighlight{};
    std::any occurrencesHighlightDelay{};
    std::any occurrencesHighlightFromAllProviders{};
    std::any overtypeOnPaste{};
    std::any overviewRulerBorder{};
    std::any overviewRulerLanes{};
    std::any padding{};
    std::any pasteAs{};
    std::any parameterHints{};
    std::any peekWidgetDefaultFocus{};
    std::any placeholder{};
    std::any definitionLinkOpensInPeek{};
    std::any quickSuggestions{};
    std::any quickSuggestionsDelay{};
    std::any experiment{};
    std::any mode{};
    std::any readOnly{};
    std::any readOnlyMessage{};
    std::any renameOnType{};
    std::any renderControlCharacters{};
    std::any renderFinalNewline{};
    std::any renderLineHighlight{};
    std::any renderLineHighlightOnlyWhenFocus{};
    std::any renderValidationDecorations{};
    std::any renderWhitespace{};
    std::any revealHorizontalRightPadding{};
    std::any roundedSelection{};
    std::any rulers{};
    std::any scrollbar{};
    std::any scrollBeyondLastColumn{};
    std::any scrollBeyondLastLine{};
    std::any scrollOnMiddleClick{};
    std::any scrollPredominantAxis{};
    std::any selectionClipboard{};
    std::any selectionHighlight{};
    std::any selectionHighlightMaxLength{};
    std::any selectionHighlightMultiline{};
    std::any selectedTextMatchMode{};
    std::any selectOnLineNumbers{};
    std::any showFoldingControls{};
    std::any showUnused{};
    std::any showDeprecated{};
    std::any inlayHints{};
    std::any snippetSuggestions{};
    std::any smartSelect{};
    std::any smoothScrolling{};
    std::any stopRenderingLineAfter{};
    std::any suggest{};
    std::any inlineSuggest{};
    std::any inlineCompletionsAccessibilityVerbose{};
    std::any suggestFontSize{};
    std::any suggestLineHeight{};
    std::any suggestOnTriggerCharacters{};
    std::any suggestSelection{};
    std::any tabCompletion{};
    std::any tabIndex{};
    std::any trimWhitespaceOnDelete{};
    std::any unicodeHighlight{};
    std::any unusualLineTerminators{};
    std::any useShadowDOM{};
    std::any useTabStops{};
    std::any wordBreak{};
    std::any wordSegmenterLocales{};
    std::any wordSeparators{};
    std::any wordWrap{};
    std::any wordWrapIndicator{};
    std::any wordWrapBreakAfterCharacters{};
    std::any wordWrapBreakBeforeCharacters{};
    std::any wordWrapColumn{};
    std::any wordWrapOverride1{};
    std::any wordWrapOverride2{};
    std::any wrapOnEscapedLineFeeds{};
    std::any effectiveCursorStyle{};
    std::any editorClassName{};
    std::any defaultColorDecorators{};
    std::any pixelRatio{};
    std::any tabFocusMode{};
    std::any layoutInfo{};
    std::any wrappingInfo{};
    std::any wrappingIndent{};
    std::any wrappingStrategy{};
    std::any effectiveEditContextEnabled{};
    std::any effectiveAllowVariableFonts{};
    std::any effectiveFullwidthCharacterWidth{};
    WrappingIndentOption() = default;
    // TS method: super(EditorOption.wrappingIndent, 'wrappingIndent', WrappingIndent.Same,
    // TS method: public validate(input: unknown): WrappingIndent {
    // TS method: switch (input) {
    // TS method: if (accessibilitySupport === AccessibilitySupport.Enabled) {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: EditorWrappingInfo): EditorWrappingInfo {
};

// 对位 editorOptions.ts :5783 interface EditorWrappingInfo
struct EditorWrappingInfo
{
    bool isDominatedByLongLines;
    bool isWordWrapMinified;
    bool isViewportWrapping;
    double wrappingColumn;
};

// 对位 editorOptions.ts :5790 class EditorWrappingInfoComputer
class EditorWrappingInfoComputer : public ComputedEditorOption
{
public:
    std::any isDominatedByLongLines{};
    std::any isWordWrapMinified{};
    std::any isViewportWrapping{};
    std::any wrappingColumn{};
    EditorWrappingInfoComputer() = default;
    // TS method: super(EditorOption.wrappingInfo, {
    // TS method: public compute(env: IEnvironmentalOptions, options: IComputedEditorOptions, _: EditorWrappingInfo): EditorWrappingInfo {
};

// 对位 editorOptions.ts :5820 interface IDropIntoEditorOptions
struct IDropIntoEditorOptions
{
    std::optional<bool> enabled;
    std::optional<QString> showDropSelector;
};

// 对位 editorOptions.ts :5837 type EditorDropIntoEditorOptions
using EditorDropIntoEditorOptions = std::any;

// 对位 editorOptions.ts :5839 class EditorDropIntoEditor
class EditorDropIntoEditor : public BaseEditorOption
{
public:
    std::any type{};
    std::any default_{};
    std::any markdownDescription{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any enabled{};
    std::any showDropSelector{};
    EditorDropIntoEditor() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorDropIntoEditorOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :5887 interface IPasteAsOptions
struct IPasteAsOptions
{
    std::optional<bool> enabled;
    std::optional<QString> showPasteSelector;
};

// 对位 editorOptions.ts :5904 type EditorPasteAsOptions
using EditorPasteAsOptions = std::any;

// 对位 editorOptions.ts :5906 class EditorPasteAs
class EditorPasteAs : public BaseEditorOption
{
public:
    std::any type{};
    std::any default_{};
    std::any markdownDescription{};
    std::any enum_{};
    std::any enumDescriptions{};
    std::any enabled{};
    std::any showPasteSelector{};
    EditorPasteAs() = default;
    // TS method: super(
    // TS method: public validate(_input: unknown): EditorPasteAsOptions {
    // TS method: if (!_input || typeof _input !== 'object') {
};

// 对位 editorOptions.ts :5952 const editorOptionsRegistry
inline std::vector<std::any> editorOptionsRegistry;

// 对位 editorOptions.ts :5954 function register
inline std::any register_() { return {}; }

// 对位 editorOptions.ts :6144 const EditorOptions
inline const struct
{ // 对位 const 对象 EditorOptions 的键集合
    std::any acceptSuggestionOnCommitCharacter;
    std::any acceptSuggestionOnEnter;
    std::any accessibilitySupport;
    std::any accessibilityPageSize;
    std::any allowOverflow;
    std::any allowVariableLineHeights;
    std::any allowVariableFonts;
    std::any allowVariableFontsInAccessibilityMode;
    std::any ariaLabel;
    std::any ariaRequired;
    std::any screenReaderAnnounceInlineSuggestion;
    std::any autoClosingBrackets;
    std::any autoClosingComments;
    std::any autoClosingDelete;
    std::any autoClosingOvertype;
    std::any autoClosingQuotes;
    std::any autoIndent;
    std::any autoIndentOnPaste;
    std::any autoIndentOnPasteWithinString;
    std::any automaticLayout;
    std::any autoSurround;
    std::any bracketPairColorization;
    std::any bracketPairGuides;
    std::any stickyTabStops;
    std::any codeLens;
    std::any codeLensFontFamily;
    std::any codeLensFontSize;
    std::any colorDecorators;
    std::any colorDecoratorActivatedOn;
    std::any colorDecoratorsLimit;
    std::any columnSelection;
    std::any comments;
    std::any contextmenu;
    std::any copyWithSyntaxHighlighting;
    std::any cursorBlinking;
    std::any cursorSmoothCaretAnimation;
    std::any cursorStyle;
    std::any overtypeCursorStyle;
    std::any cursorSurroundingLines;
    std::any cursorSurroundingLinesStyle;
    std::any cursorWidth;
    std::any cursorHeight;
    std::any disableLayerHinting;
    std::any disableMonospaceOptimizations;
    std::any domReadOnly;
    std::any doubleClickSelectsBlock;
    std::any dragAndDrop;
    std::any emptySelectionClipboard;
    std::any dropIntoEditor;
    std::any editContext;
    std::any renderRichScreenReaderContent;
    std::any stickyScroll;
    std::any experimentalGpuAcceleration;
    std::any experimentalWhitespaceRendering;
    std::any extraEditorClassName;
    std::any fastScrollSensitivity;
    std::any find;
    std::any fixedOverflowWidgets;
    std::any folding;
    std::any foldingStrategy;
    std::any foldingHighlight;
    std::any foldingImportsByDefault;
    std::any foldingMaximumRegions;
    std::any unfoldOnClickAfterEndOfLine;
    std::any fontFamily;
    std::any fontInfo;
    std::any fontLigatures2;
    std::any fontSize;
    std::any fontWeight;
    std::any fontVariations;
    std::any formatOnPaste;
    std::any formatOnType;
    std::any fullwidthCharacterWidth;
    std::any glyphMargin;
    std::any gotoLocation;
    std::any hideCursorInOverviewRuler;
    std::any hover;
    std::any inDiffEditor;
    std::any inertialScroll;
    std::any letterSpacing;
    std::any lightbulb;
    std::any lineDecorationsWidth;
    std::any lineHeight;
    std::any lineNumbers;
    std::any lineNumbersMinChars;
    std::any linkedEditing;
    std::any links;
    std::any markdownImages;
    std::any matchBrackets;
    std::any minimap;
    std::any mouseStyle;
    std::any mouseWheelScrollSensitivity;
    std::any mouseWheelZoom;
    std::any multiCursorMergeOverlapping;
    std::any multiCursorModifier;
    std::any mouseMiddleClickAction;
    std::any multiCursorPaste;
    std::any multiCursorLimit;
    std::any occurrencesHighlight;
    std::any occurrencesHighlightDelay;
    std::any occurrencesHighlightFromAllProviders;
    std::any overtypeOnPaste;
    std::any overviewRulerBorder;
    std::any overviewRulerLanes;
    std::any padding;
    std::any pasteAs;
    std::any parameterHints;
    std::any peekWidgetDefaultFocus;
    std::any placeholder;
    std::any definitionLinkOpensInPeek;
    std::any quickSuggestions;
    std::any quickSuggestionsDelay;
    std::any readOnly;
    std::any readOnlyMessage;
    std::any renameOnType;
    std::any renderControlCharacters;
    std::any renderFinalNewline;
    std::any renderLineHighlight;
    std::any renderLineHighlightOnlyWhenFocus;
    std::any renderValidationDecorations;
    std::any renderWhitespace;
    std::any revealHorizontalRightPadding;
    std::any roundedSelection;
    std::any rulers;
    std::any scrollbar;
    std::any scrollBeyondLastColumn;
    std::any scrollBeyondLastLine;
    std::any scrollOnMiddleClick;
    std::any scrollPredominantAxis;
    std::any selectionClipboard;
    std::any selectionHighlight;
    std::any selectionHighlightMaxLength;
    std::any selectionHighlightMultiline;
    std::any selectedTextMatchMode;
    std::any selectOnLineNumbers;
    std::any showFoldingControls;
    std::any showUnused;
    std::any showDeprecated;
    std::any inlayHints;
    std::any snippetSuggestions;
    std::any smartSelect;
    std::any smoothScrolling;
    std::any stopRenderingLineAfter;
    std::any suggest;
    std::any inlineSuggest;
    std::any inlineCompletionsAccessibilityVerbose;
    std::any suggestFontSize;
    std::any suggestLineHeight;
    std::any suggestOnTriggerCharacters;
    std::any suggestSelection;
    std::any tabCompletion;
    std::any tabIndex;
    std::any trimWhitespaceOnDelete;
    std::any unicodeHighlight;
    std::any unusualLineTerminators;
    std::any useShadowDOM;
    std::any useTabStops;
    std::any wordBreak;
    std::any wordSegmenterLocales;
    std::any wordSeparators;
    std::any wordWrap;
    std::any wordWrapIndicator;
    std::any wordWrapBreakAfterCharacters;
    std::any wordWrapBreakBeforeCharacters;
    std::any wordWrapColumn;
    std::any wordWrapOverride1;
    std::any wordWrapOverride2;
    std::any wrapOnEscapedLineFeeds;
    std::any effectiveCursorStyle;
    std::any editorClassName;
    std::any defaultColorDecorators;
    std::any pixelRatio;
    std::any tabFocusMode;
    std::any layoutInfo;
    std::any wrappingInfo;
    std::any wrappingIndent;
    std::any wrappingStrategy;
    std::any effectiveEditContextEnabled;
    std::any effectiveAllowVariableFonts;
    std::any effectiveFullwidthCharacterWidth;
} EditorOptions{};

// 对位 editorOptions.ts :7096 type EditorOptionsType
using EditorOptionsType = std::any;

// 对位 editorOptions.ts :7097 type FindEditorOptionsKeyById
using FindEditorOptionsKeyById = std::any;

// 对位 editorOptions.ts :7099 type ComputedEditorOptionValue
using ComputedEditorOptionValue = std::any;

// 对位 editorOptions.ts :7100 type FindComputedEditorOptionValueById
using FindComputedEditorOptionValueById = std::any;

// 对位 editorOptions.ts :7102 type MouseMiddleClickAction
using MouseMiddleClickAction = QString;

} // namespace nextpilot::plotscope::editor::config
