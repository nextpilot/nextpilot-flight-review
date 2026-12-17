// 本文件对位 VSCode 1.148.0 src/vs/editor/common/standalone/standaloneEnums.ts（机械对位生成）。
// 符号名/枚举值/字段名一比一；类型保守映射（std::any/QString/vector/map/optional）。
#pragma once

#include <any>
#include <functional>
#include <map>
#include <optional>
#include <vector>

#include <QString>

namespace nextpilot::plotscope::editor::standalone_standaloneEnums {

// 对位 standalone/standaloneEnums.ts :9 enum AccessibilitySupport
enum class AccessibilitySupport
{
    Unknown = 0,
    Disabled = 1,
    Enabled = 2,
};

// 对位 standalone/standaloneEnums.ts :18 enum CodeActionTriggerType
enum class CodeActionTriggerType
{
    Invoke = 1,
    Auto = 2,
};

// 对位 standalone/standaloneEnums.ts :23 enum CompletionItemInsertTextRule
enum class CompletionItemInsertTextRule
{
    None = 0,
    KeepWhitespace = 1,
    InsertAsSnippet = 4,
};

// 对位 standalone/standaloneEnums.ts :36 enum CompletionItemKind
enum class CompletionItemKind
{
    Method = 0,
    Function = 1,
    Constructor = 2,
    Field = 3,
    Variable = 4,
    Class = 5,
    Struct = 6,
    Interface = 7,
    Module = 8,
    Property = 9,
    Event = 10,
    Operator = 11,
    Unit = 12,
    Value = 13,
    Constant = 14,
    Enum = 15,
    EnumMember = 16,
    Keyword = 17,
    Text = 18,
    Color = 19,
    File = 20,
    Reference = 21,
    Customcolor = 22,
    Folder = 23,
    TypeParameter = 24,
    User = 25,
    Issue = 26,
    Tool = 27,
    Snippet = 28,
};

// 对位 standalone/standaloneEnums.ts :68 enum CompletionItemTag
enum class CompletionItemTag
{
    Deprecated = 1,
};

// 对位 standalone/standaloneEnums.ts :75 enum CompletionTriggerKind
enum class CompletionTriggerKind
{
    Invoke = 0,
    TriggerCharacter = 1,
    TriggerForIncompleteCompletions = 2,
};

// 对位 standalone/standaloneEnums.ts :84 enum ContentWidgetPositionPreference
enum class ContentWidgetPositionPreference
{
    EXACT = 0,
    ABOVE = 1,
    BELOW = 2,
};

// 对位 standalone/standaloneEnums.ts :102 enum CursorChangeReason
enum class CursorChangeReason
{
    NotSet = 0,
    ContentFlush = 1,
    RecoverFromMarkers = 2,
    Explicit = 3,
    Paste = 4,
    Undo = 5,
    Redo = 6,
};

// 对位 standalone/standaloneEnums.ts :136 enum DefaultEndOfLine
enum class DefaultEndOfLine
{
    LF = 1,
    CRLF = 2,
};

// 对位 standalone/standaloneEnums.ts :150 enum DocumentHighlightKind
enum class DocumentHighlightKind
{
    Text = 0,
    Read = 1,
    Write = 2,
};

// 对位 standalone/standaloneEnums.ts :168 enum EditorAutoIndentStrategy
enum class EditorAutoIndentStrategy
{
    None = 0,
    Keep = 1,
    Brackets = 2,
    Advanced = 3,
    Full = 4,
};

// 对位 standalone/standaloneEnums.ts :176 enum EditorOption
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
};

// 对位 standalone/standaloneEnums.ts :362 enum EndOfLinePreference
enum class EndOfLinePreference
{
    TextDefined = 0,
    LF = 1,
    CRLF = 2,
};

// 对位 standalone/standaloneEnums.ts :380 enum EndOfLineSequence
enum class EndOfLineSequence
{
    LF = 0,
    CRLF = 1,
};

// 对位 standalone/standaloneEnums.ts :394 enum GlyphMarginLane
enum class GlyphMarginLane
{
    Left = 1,
    Center = 2,
    Right = 3,
};

// 对位 standalone/standaloneEnums.ts :400 enum HoverVerbosityAction
enum class HoverVerbosityAction
{
    Increase = 0,
    Decrease = 1,
};

// 对位 standalone/standaloneEnums.ts :414 enum IndentAction
enum class IndentAction
{
    None = 0,
    Indent = 1,
    IndentOutdent = 2,
    Outdent = 3,
};

// 对位 standalone/standaloneEnums.ts :435 enum InjectedTextCursorStops
enum class InjectedTextCursorStops
{
    Both = 0,
    Right = 1,
    Left = 2,
    None = 3,
};

// 对位 standalone/standaloneEnums.ts :442 enum InlayHintKind
enum class InlayHintKind
{
    Type = 1,
    Parameter = 2,
};

// 对位 standalone/standaloneEnums.ts :447 enum InlineCompletionEndOfLifeReasonKind
enum class InlineCompletionEndOfLifeReasonKind
{
    Accepted = 0,
    Rejected = 1,
    Ignored = 2,
};

// 对位 standalone/standaloneEnums.ts :453 enum InlineCompletionHintStyle
enum class InlineCompletionHintStyle
{
    Code = 1,
    Label = 2,
};

// 对位 standalone/standaloneEnums.ts :461 enum InlineCompletionTriggerKind
enum class InlineCompletionTriggerKind
{
    Automatic = 0,
    Explicit = 1,
};

// 对位 standalone/standaloneEnums.ts :478 enum KeyCode
enum class KeyCode
{
    DependsOnKbLayout = -1,
    Unknown = 0,
    Backspace = 1,
    Tab = 2,
    Enter = 3,
    Shift = 4,
    Ctrl = 5,
    Alt = 6,
    PauseBreak = 7,
    CapsLock = 8,
    Escape = 9,
    Space = 10,
    PageUp = 11,
    PageDown = 12,
    End = 13,
    Home = 14,
    LeftArrow = 15,
    UpArrow = 16,
    RightArrow = 17,
    DownArrow = 18,
    Insert = 19,
    Delete = 20,
    Digit0 = 21,
    Digit1 = 22,
    Digit2 = 23,
    Digit3 = 24,
    Digit4 = 25,
    Digit5 = 26,
    Digit6 = 27,
    Digit7 = 28,
    Digit8 = 29,
    Digit9 = 30,
    KeyA = 31,
    KeyB = 32,
    KeyC = 33,
    KeyD = 34,
    KeyE = 35,
    KeyF = 36,
    KeyG = 37,
    KeyH = 38,
    KeyI = 39,
    KeyJ = 40,
    KeyK = 41,
    KeyL = 42,
    KeyM = 43,
    KeyN = 44,
    KeyO = 45,
    KeyP = 46,
    KeyQ = 47,
    KeyR = 48,
    KeyS = 49,
    KeyT = 50,
    KeyU = 51,
    KeyV = 52,
    KeyW = 53,
    KeyX = 54,
    KeyY = 55,
    KeyZ = 56,
    Meta = 57,
    ContextMenu = 58,
    F1 = 59,
    F2 = 60,
    F3 = 61,
    F4 = 62,
    F5 = 63,
    F6 = 64,
    F7 = 65,
    F8 = 66,
    F9 = 67,
    F10 = 68,
    F11 = 69,
    F12 = 70,
    F13 = 71,
    F14 = 72,
    F15 = 73,
    F16 = 74,
    F17 = 75,
    F18 = 76,
    F19 = 77,
    F20 = 78,
    F21 = 79,
    F22 = 80,
    F23 = 81,
    F24 = 82,
    NumLock = 83,
    ScrollLock = 84,
    Semicolon = 85,
    Equal = 86,
    Comma = 87,
    Minus = 88,
    Period = 89,
    Slash = 90,
    Backquote = 91,
    BracketLeft = 92,
    Backslash = 93,
    BracketRight = 94,
    Quote = 95,
    OEM_8 = 96,
    IntlBackslash = 97,
    Numpad0 = 98,
    Numpad1 = 99,
    Numpad2 = 100,
    Numpad3 = 101,
    Numpad4 = 102,
    Numpad5 = 103,
    Numpad6 = 104,
    Numpad7 = 105,
    Numpad8 = 106,
    Numpad9 = 107,
    NumpadMultiply = 108,
    NumpadAdd = 109,
    NUMPAD_SEPARATOR = 110,
    NumpadSubtract = 111,
    NumpadDecimal = 112,
    NumpadDivide = 113,
    KEY_IN_COMPOSITION = 114,
    ABNT_C1 = 115,
    ABNT_C2 = 116,
    AudioVolumeMute = 117,
    AudioVolumeUp = 118,
    AudioVolumeDown = 119,
    BrowserSearch = 120,
    BrowserHome = 121,
    BrowserBack = 122,
    BrowserForward = 123,
    MediaTrackNext = 124,
    MediaTrackPrevious = 125,
    MediaStop = 126,
    MediaPlayPause = 127,
    LaunchMediaPlayer = 128,
    LaunchMail = 129,
    LaunchApp2 = 130,
    Clear = 131,
    MAX_VALUE = 132,
    Hint = 1,
    Info = 2,
    Warning = 4,
    Error = 8,
    Unnecessary = 1,
    Deprecated = 2,
    Inline = 1,
    Gutter = 2,
    Normal = 1,
    Underlined = 2,
    UNKNOWN = 0,
    TEXTAREA = 1,
    GUTTER_GLYPH_MARGIN = 2,
    GUTTER_LINE_NUMBERS = 3,
    GUTTER_LINE_DECORATIONS = 4,
    GUTTER_VIEW_ZONE = 5,
    CONTENT_TEXT = 6,
    CONTENT_EMPTY = 7,
    CONTENT_VIEW_ZONE = 8,
    CONTENT_WIDGET = 9,
    OVERVIEW_RULER = 10,
    SCROLLBAR = 11,
    OVERLAY_WIDGET = 12,
    OUTSIDE_EDITOR = 13,
    AIGenerated = 1,
    Invoke = 0,
    Automatic = 1,
    TOP_RIGHT_CORNER = 0,
    BOTTOM_RIGHT_CORNER = 1,
    TOP_CENTER = 2,
    Left = 1,
    Center = 2,
    Right = 4,
    Full = 7,
    Word = 0,
    Line = 1,
    Suggest = 2,
    None = 2,
    LeftOfInjectedText = 3,
    RightOfInjectedText = 4,
    Off = 0,
    On = 1,
    Relative = 2,
    Interval = 3,
    Custom = 4,
    Text = 1,
    Blocks = 2,
    Smooth = 0,
    Immediate = 1,
    Auto = 1,
    Hidden = 2,
    Visible = 3,
    LTR = 0,
    RTL = 1,
    TriggerCharacter = 2,
    ContentChange = 3,
    File = 0,
    Module = 1,
    Namespace = 2,
    Package = 3,
    Class = 4,
    Method = 5,
    Property = 6,
    Field = 7,
    Constructor = 8,
    Enum = 9,
    Interface = 10,
    Function = 11,
    Variable = 12,
    Constant = 13,
    String = 14,
    Number = 15,
    Boolean = 16,
    Array = 17,
    Object = 18,
    Key = 19,
    Null = 20,
    EnumMember = 21,
    Struct = 22,
    Event = 23,
    Operator = 24,
    TypeParameter = 25,
    Blink = 1,
    Phase = 3,
    Expand = 4,
    Solid = 5,
    Block = 2,
    Underline = 3,
    LineThin = 4,
    BlockOutline = 5,
    UnderlineThin = 6,
    AlwaysGrowsWhenTypingAtEdges = 0,
    NeverGrowsWhenTypingAtEdges = 1,
    GrowsOnlyWhenTypingBefore = 2,
    GrowsOnlyWhenTypingAfter = 3,
    Same = 1,
    Indent = 2,
    DeepIndent = 3,
};

// 对位 standalone/standaloneEnums.ts :678 enum MarkerSeverity
enum class MarkerSeverity
{
    Hint = 1,
    Info = 2,
    Warning = 4,
    Error = 8,
};

// 对位 standalone/standaloneEnums.ts :685 enum MarkerTag
enum class MarkerTag
{
    Unnecessary = 1,
    Deprecated = 2,
};

// 对位 standalone/standaloneEnums.ts :693 enum MinimapPosition
enum class MinimapPosition
{
    Inline = 1,
    Gutter = 2,
};

// 对位 standalone/standaloneEnums.ts :701 enum MinimapSectionHeaderStyle
enum class MinimapSectionHeaderStyle
{
    Normal = 1,
    Underlined = 2,
};

// 对位 standalone/standaloneEnums.ts :709 enum MouseTargetType
enum class MouseTargetType
{
    UNKNOWN = 0,
    TEXTAREA = 1,
    GUTTER_GLYPH_MARGIN = 2,
    GUTTER_LINE_NUMBERS = 3,
    GUTTER_LINE_DECORATIONS = 4,
    GUTTER_VIEW_ZONE = 5,
    CONTENT_TEXT = 6,
    CONTENT_EMPTY = 7,
    CONTENT_VIEW_ZONE = 8,
    CONTENT_WIDGET = 9,
    OVERVIEW_RULER = 10,
    SCROLLBAR = 11,
    OVERLAY_WIDGET = 12,
    OUTSIDE_EDITOR = 13,
};

// 对位 standalone/standaloneEnums.ts :768 enum NewSymbolNameTag
enum class NewSymbolNameTag
{
    AIGenerated = 1,
};

// 对位 standalone/standaloneEnums.ts :772 enum NewSymbolNameTriggerKind
enum class NewSymbolNameTriggerKind
{
    Invoke = 0,
    Automatic = 1,
};

// 对位 standalone/standaloneEnums.ts :780 enum OverlayWidgetPositionPreference
enum class OverlayWidgetPositionPreference
{
    TOP_RIGHT_CORNER = 0,
    BOTTOM_RIGHT_CORNER = 1,
    TOP_CENTER = 2,
};

// 对位 standalone/standaloneEnums.ts :798 enum OverviewRulerLane
enum class OverviewRulerLane
{
    Left = 1,
    Center = 2,
    Right = 4,
    Full = 7,
};

// 对位 standalone/standaloneEnums.ts :808 enum PartialAcceptTriggerKind
enum class PartialAcceptTriggerKind
{
    Word = 0,
    Line = 1,
    Suggest = 2,
};

// 对位 standalone/standaloneEnums.ts :814 enum PositionAffinity
enum class PositionAffinity
{
    Left = 0,
    Right = 1,
    None = 2,
    LeftOfInjectedText = 3,
    RightOfInjectedText = 4,
};

// 对位 standalone/standaloneEnums.ts :837 enum RenderLineNumbersType
enum class RenderLineNumbersType
{
    Off = 0,
    On = 1,
    Relative = 2,
    Interval = 3,
    Custom = 4,
};

// 对位 standalone/standaloneEnums.ts :845 enum RenderMinimap
enum class RenderMinimap
{
    None = 0,
    Text = 1,
    Blocks = 2,
};

// 对位 standalone/standaloneEnums.ts :851 enum ScrollType
enum class ScrollType
{
    Smooth = 0,
    Immediate = 1,
};

// 对位 standalone/standaloneEnums.ts :856 enum ScrollbarVisibility
enum class ScrollbarVisibility
{
    Auto = 1,
    Hidden = 2,
    Visible = 3,
};

// 对位 standalone/standaloneEnums.ts :865 enum SelectionDirection
enum class SelectionDirection
{
    LTR = 0,
    RTL = 1,
};

// 对位 standalone/standaloneEnums.ts :876 enum ShowLightbulbIconMode
enum class ShowLightbulbIconMode
{
};

// 对位 standalone/standaloneEnums.ts :882 enum SignatureHelpTriggerKind
enum class SignatureHelpTriggerKind
{
    Invoke = 1,
    TriggerCharacter = 2,
    ContentChange = 3,
};

// 对位 standalone/standaloneEnums.ts :891 enum SymbolKind
enum class SymbolKind
{
    File = 0,
    Module = 1,
    Namespace = 2,
    Package = 3,
    Class = 4,
    Method = 5,
    Property = 6,
    Field = 7,
    Constructor = 8,
    Enum = 9,
    Interface = 10,
    Function = 11,
    Variable = 12,
    Constant = 13,
    String = 14,
    Number = 15,
    Boolean = 16,
    Array = 17,
    Object = 18,
    Key = 19,
    Null = 20,
    EnumMember = 21,
    Struct = 22,
    Event = 23,
    Operator = 24,
    TypeParameter = 25,
};

// 对位 standalone/standaloneEnums.ts :920 enum SymbolTag
enum class SymbolTag
{
    Deprecated = 1,
};

// 对位 standalone/standaloneEnums.ts :927 enum TextDirection
enum class TextDirection
{
    LTR = 0,
    RTL = 1,
};

// 对位 standalone/standaloneEnums.ts :935 enum TextEditorCursorBlinkingStyle
enum class TextEditorCursorBlinkingStyle
{
    Hidden = 0,
    Blink = 1,
    Smooth = 2,
    Phase = 3,
    Expand = 4,
    Solid = 5,
};

// 对位 standalone/standaloneEnums.ts :965 enum TextEditorCursorStyle
enum class TextEditorCursorStyle
{
    Line = 1,
    Block = 2,
    Underline = 3,
    LineThin = 4,
    BlockOutline = 5,
    UnderlineThin = 6,
};

// 对位 standalone/standaloneEnums.ts :996 enum TrackedRangeStickiness
enum class TrackedRangeStickiness
{
    AlwaysGrowsWhenTypingAtEdges = 0,
    NeverGrowsWhenTypingAtEdges = 1,
    GrowsOnlyWhenTypingBefore = 2,
    GrowsOnlyWhenTypingAfter = 3,
};

// 对位 standalone/standaloneEnums.ts :1006 enum WrappingIndent
enum class WrappingIndent
{
    None = 0,
    Same = 1,
    Indent = 2,
    DeepIndent = 3,
};

} // namespace nextpilot::plotscope::editor::standalone_standaloneEnums
