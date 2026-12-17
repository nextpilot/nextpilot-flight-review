#pragma once

// languages.h —— 对位 VSCode editor/common/languages.ts 的文档符号子集 + provider 注册表。
//
// 基准出处：
//   src/vs/editor/common/languages.ts                     SymbolKind / DocumentSymbol / DocumentSymbolProvider
//   src/vs/editor/common/languageFeatureRegistry.ts       LanguageFeatureRegistry<DocumentSymbolProvider>
//
// 层级归属：契约属 common（基准就放在 editor/common/languages.ts）。文件里原本还混着
// DocumentSymbolProviderRegistry 与 OutlineModel 算法——注册表已按基准归位到
// contrib/documentSymbols/browser/documentSymbols.{h,cpp}（对位 documentSymbols.ts 里的
// LanguageFeatureRegistry<DocumentSymbolProvider> 实例），算法留在
// contrib/documentSymbols/browser/outlineModel.ts 对位物。common 层因此不再反向依赖
// contrib/browser，本文件只放契约。
//
// 与基准的差异（已登记为对位例外）：基准 languages.ts 是含 CodeLens、
// CompletionItem 等全部语言特性的单文件；本仓按特性分文件（CodeLens 契约已并入本文件，
// 模型侧在 contrib/codelens/browser/codelens.h），故本文件只是 languages.ts 的子集。
//
// 本仓承载说明（同 codeEditor.h 的"实现范围声明"范式）：
//   * ITextModel → OutlineTarget（uri + languageId + 源码字节）。基准 provider 拿模型读
//     行文本；本仓 ps_language_service 属语言层，不得反向依赖视图层 ICodeEditor，
//     故以目标文档投影替代，语义等价。
//   * Promise<DocumentSymbol[]> → 同步返回（C++ 无 Promise，属承载差异）。
//   * core::IRange / core::Range / core::Position 直接用 core/ 下真身（只保留行/列四元，无 UTF-16 offset 概念）。
//   * IDisposable 返回值 → register/unregister 成对（语言层无 service 容器可回收）。

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <cstdint>
#include <memory>
#include <optional>
#include <variant>

#include "base/common/event.h"
#include "base/common/htmlContent.h"
#include "base/common/themables.h"
#include "editor/common/core/position.h"
#include "editor/common/core/range.h"

namespace nextpilot::plotscope::editor {

// 对位基准 languages.ts:130 的 SymbolKind（无显式赋值，顺序即值域，禁止重排）。
enum class SymbolKind
{
    File = 0,
    Module,
    Namespace,
    Package,
    Class,
    Method,
    Property,
    Field,
    Constructor,
    Enum,
    Interface,
    Function,
    Variable,
    Constant,
    String,
    Number,
    Boolean,
    Array,
    Object,
    Key,
    Null,
    EnumMember,
    Struct,
    Event,
    Operator,
    TypeParameter
};

// 对位基准 SymbolKinds.toLocalizedString：符号面板/大纲显示的类别名。
QString symbolKindLabel(SymbolKind kind);

// Range / IRange 的唯一真身在 editor/common/core/range.h（本文件 include 后只用不声明）：
// 基准 languages.ts:19 `import { IRange, Range } from './core/range.js';`，两者定义在
// core/range.ts:11（IRange）/ :33（class Range）。本文件按基准字段原样使用 core::IRange，
// 少数基准用类的位置用 core::Range；不再本地重复声明四元 POD。

// 对位基准 languages.ts:145 DocumentSymbol。children 承载层级（本仓 provider 目前只产顶层，
// 层级留给后续 LSP 接入，字段与基准同名同位）。
struct DocumentSymbol
{
    QString name;
    QString detail;
    SymbolKind kind = SymbolKind::Variable;
    core::IRange range;
    core::IRange selectionRange;
    QList<DocumentSymbol> children;
};

// 对位基准 ITextModel 的最小投影：provider 的输入。
struct OutlineTarget
{
    QString uri;
    QString languageId;
    QByteArray source;
};

// 对位基准 languages.ts:1486 DocumentSymbolProvider。
// DocumentSelector → languageIds()（空表示不限语言，对位基准 '*' selector）。
class DocumentSymbolProvider
{
public:
    virtual ~DocumentSymbolProvider() = default;
    virtual QString displayName() const { return QString(); }
    virtual QStringList languageIds() const = 0;
    virtual QList<DocumentSymbol> provideDocumentSymbols(const OutlineTarget &target) = 0;
};

// ==================== Code Lens 契约（对位基准同文件 languages.ts:2484-2502） ====================

// 对位基准 languages.ts:2484 Command（本仓只保留 id/title，arguments 用字符串列表承载）。
struct CodeLensCommand
{
    QString id;
    QString title;
    QStringList arguments;
};

// 对位基准 languages.ts:2484 CodeLens。
struct CodeLens
{
    core::IRange range;
    QString id;
    CodeLensCommand command;
    bool hasCommand = false;
};

// 对位基准 languages.ts:2490 CodeLensList（本仓同步返回，dispose 语义由 provider 自行管理）。
struct CodeLensList
{
    QList<CodeLens> lenses;
};

// 对位基准 languages.ts:2495 CodeLensProvider。
// languageIds 空 = 不限语言（对位 '*' selector）。
class CodeLensProvider
{
public:
    virtual ~CodeLensProvider() = default;
    virtual QString displayName() const { return QString(); }
    virtual QStringList languageIds() const = 0;
    virtual CodeLensList provideCodeLenses(const OutlineTarget &target) = 0;
};

// ==================== tokenization 组（对位 languages.ts:35-183） ====================

// 对位 languages.ts:35 ILanguageIdCodec。
class ILanguageIdCodec
{
public:
    virtual ~ILanguageIdCodec() = default;
    virtual int encodeLanguageId(const QString &languageId) const = 0;
    virtual QString decodeLanguageId(int languageId) const = 0;
};

// 对位 languages.ts:40 Token。
struct Token
{
    int offset = 0;
    QString type;
    QString language;
    QString toString() const { return QStringLiteral("(%1, %2)").arg(offset).arg(type); }
};

// 对位 languages.ts:172 IState（分词器跨行状态）。
class IState
{
public:
    virtual ~IState() = default;
    virtual std::shared_ptr<IState> clone() const = 0;
    virtual bool equals(const IState &other) const = 0;
};

// 对位 languages.ts:58 TokenizationResult。
struct TokenizationResult
{
    QList<Token> tokens;
    std::shared_ptr<IState> endState;
};

// 对位 languages.ts:71 IFontToken。
struct IFontToken
{
    int startIndex = 0;
    int endIndex = 0;
    std::optional<QString> fontFamily;
    std::optional<double> fontSizeMultiplier;
    std::optional<double> lineHeightMultiplier;
};

// 对位 languages.ts:82 EncodedTokenizationResult。
struct EncodedTokenizationResult
{
    QList<uint32_t> tokens;
    QList<IFontToken> fontInfo;
    std::shared_ptr<IState> endState;
};

// 对位 languages.ts:99 SyntaxNode。
struct SyntaxNode
{
    int startIndex = 0;
    int endIndex = 0;
    core::Position startPosition;
    core::Position endPosition;
};

// 对位 languages.ts:106 QueryCapture。
struct QueryCapture
{
    QString name;
    std::optional<QString> text;
    SyntaxNode node;
    int encodedLanguageId = 0;
};

// 对位 languages.ts:153 IBackgroundTokenizationStore。
class IBackgroundTokenizationStore
{
public:
    virtual ~IBackgroundTokenizationStore() = default;
    virtual void setTokens(const QList<QVariant> &tokens) = 0;
    virtual void setFontInfo(const QList<IFontToken> &changes) = 0;
    virtual void setEndState(int lineNumber, const std::shared_ptr<IState> &state) = 0;
    virtual void backgroundTokenizationFinished() = 0;
};

// 对位 languages.ts:138 IBackgroundTokenizer。
class IBackgroundTokenizer
{
public:
    virtual ~IBackgroundTokenizer() = default;
    virtual void requestTokens(int startLineNumber, int endLineNumberExclusive) = 0;
    virtual void reportMismatchingTokens(int lineNumber) {}
};

// 对位 languages.ts:116 ITokenizationSupport。
class ITokenizationSupport
{
public:
    virtual ~ITokenizationSupport() = default;
    virtual std::shared_ptr<IState> getInitialState() const = 0;
    virtual TokenizationResult tokenize(const QString &line, bool hasEOL, const std::shared_ptr<IState> &state) = 0;
    virtual EncodedTokenizationResult tokenizeEncoded(const QString &line, bool hasEOL,
                                                      const std::shared_ptr<IState> &state) = 0;
};

// ==================== hover 组（对位 languages.ts:189-253） ====================

// 对位 languages.ts:244 HoverVerbosityAction。
enum class HoverVerbosityAction
{
    Increase,
    Decrease
};

// 对位 languages.ts:233 HoverVerbosityRequest。
// clang-format off
template <typename THover>
struct HoverVerbosityRequest
// clang-format on
{
    int verbosityDelta = 0;
    THover previousHover;
};

// 对位 languages.ts:226 HoverContext。
// clang-format off
template <typename THover>
struct HoverContext
// clang-format on
{
    std::optional<HoverVerbosityRequest<THover>> verbosityRequest;
};

// ==================== evaluatable expression 组（对位 languages.ts:260-350） ====================

// 对位 languages.ts:260 EvaluatableExpression。
struct EvaluatableExpression
{
    core::IRange range;
    std::optional<QString> expression;
};

// 对位 languages.ts:277 EvaluatableExpressionProvider。
class EvaluatableExpressionProvider
{
public:
    virtual ~EvaluatableExpressionProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual EvaluatableExpression provideEvaluatableExpression(const OutlineTarget &target, int line, int column) = 0;
};

// 对位 languages.ts:290 InlineValueContext。
struct InlineValueContext
{
    int frameId = 0;
    core::Range stoppedLocation;
};

// 对位 languages.ts:299 InlineValueText。
struct InlineValueText
{
    core::IRange range;
    QString text;
};

// 对位 languages.ts:309 InlineValueVariableLookup。
struct InlineValueVariableLookup
{
    core::IRange range;
    std::optional<QString> variableName;
    bool caseSensitiveLookup = false;
};

// 对位 languages.ts:320 InlineValueExpression。
struct InlineValueExpression
{
    core::IRange range;
    std::optional<QString> expression;
};

// 对位 languages.ts:334 InlineValue（三态联合，用 variant 忠实承载）。
using InlineValue = std::variant<InlineValueText, InlineValueVariableLookup, InlineValueExpression>;

// 对位 languages.ts:341 InlineValuesProvider。
class InlineValuesProvider
{
public:
    virtual ~InlineValuesProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual foundation::Event<void> onDidChangeInlineValues() const { return foundation::eventNoneVoid(); }
    virtual QList<InlineValue> provideInlineValues(const OutlineTarget &target, const core::Range &viewPort,
                                                   const InlineValueContext &context) = 0;
};

// ==================== completion 组（对位 languages.ts:524-736） ====================

// 对位 languages.ts:524 CompletionItemLabel。
struct CompletionItemLabel
{
    QString label;
    std::optional<QString> detail;
    std::optional<QString> description;
};

// 对位 languages.ts:534 CompletionItemInsertTextRule（位标志）。
enum class CompletionItemInsertTextRule
{
    None = 0,
    KeepWhitespace = 0b001,
    InsertAsSnippet = 0b100,
};

// 对位 languages.ts:549 CompletionItemRanges。
struct CompletionItemRanges
{
    core::IRange insert;
    core::IRange replace;
};

// 对位 languages.ts:664 PartialAcceptInfo。
struct PartialAcceptInfo
{
    int kind = 0;
    int acceptedLength = 0;
};

// 对位 languages.ts:672 PartialAcceptTriggerKind。
enum class PartialAcceptTriggerKind
{
    Word = 0,
    Line = 1,
    Suggest = 2,
};

// ==================== inline completion 组（对位 languages.ts:741-1142） ====================

// 对位 languages.ts:759 IInlineCompletionChangeHint。
struct IInlineCompletionChangeHint
{
    QVariant data;
};

// 对位 languages.ts:819 SelectedSuggestionInfo。
struct SelectedSuggestionInfo
{
    core::IRange range;
    QString text;
    int completionKind = 0;
    bool isSnippetText = false;
};

// 对位 languages.ts:797 IInlineCompletionModelInfo。
struct IInlineCompletionModelInfo
{
    QList<QVariant> models;
    QString currentModelId;
};

// 对位 languages.ts:802 IInlineCompletionModel。
struct IInlineCompletionModel
{
    QString name;
    QString id;
};

// 对位 languages.ts:814 IInlineCompletionProviderOptionValue。
struct IInlineCompletionProviderOptionValue
{
    QString id;
    QString label;
};

// 对位 languages.ts:807 IInlineCompletionProviderOption。
struct IInlineCompletionProviderOption
{
    QString id;
    QString label;
    QList<IInlineCompletionProviderOptionValue> values;
    QString currentValueId;
};

// 对位 languages.ts:913 InlineCompletionHintStyle。
enum class InlineCompletionHintStyle
{
    Code = 1,
    Label = 2
};

// 对位 languages.ts:918 IInlineCompletionHint。
struct IInlineCompletionHint
{
    core::IRange range;
    InlineCompletionHintStyle style = InlineCompletionHintStyle::Code;
    QString content;
};

// 对位 languages.ts:926 IconPath = ThemeIcon。
using IconPath = base::ThemeIcon;

// 对位 languages.ts:908 InlineCompletionWarning。
struct InlineCompletionWarning
{
    QVariant message;
    std::optional<IconPath> icon;
};

// 对位 languages.ts:943 InlineCompletionCommand。
struct InlineCompletionCommand
{
    QVariant command;
    std::optional<base::ThemeIcon> icon;
};

// 对位 languages.ts:945 InlineCompletionProviderGroupId。
using InlineCompletionProviderGroupId = QString;

// 对位 languages.ts:1079 InlineCompletionsDisposeReason。
struct InlineCompletionsDisposeReason
{
    QString kind;
};

// 对位 languages.ts:1081 InlineCompletionEndOfLifeReasonKind。
enum class InlineCompletionEndOfLifeReasonKind
{
    Accepted = 0,
    Rejected = 1,
    Ignored = 2,
};

// 对位 languages.ts:1019 ProviderId。
struct ProviderId
{
    QString id;
};

// 对位 languages.ts:1061 VersionedExtensionId。
struct VersionedExtensionId
{
    QString extensionId;
    int version = 0;
};

// 对位 languages.ts:1098 LifetimeSummary。
struct LifetimeSummary
{
    QString requestUuid;
    std::optional<QString> correlationId;
    int partiallyAccepted = 0;
    int partiallyAcceptedCountSinceOriginal = 0;
    double partiallyAcceptedRatioSinceOriginal = 0;
    int partiallyAcceptedCharactersSinceOriginal = 0;
    bool shown = false;
    double shownDuration = 0;
    double shownDurationUncollapsed = 0;
    std::optional<double> timeUntilShown;
    std::optional<double> timeUntilActuallyShown;
    double timeUntilProviderRequest = 0;
    double timeUntilProviderResponse = 0;
    std::optional<QString> notShownReason;
    QString editorType;
    std::optional<QString> viewKind;
    bool preceeded = false;
    QString languageId;
    QString requestReason;
    std::optional<QString> performanceMarkers;
    std::optional<int> cursorColumnDistance;
    std::optional<int> cursorLineDistance;
    std::optional<int> lineCountOriginal;
    std::optional<int> lineCountModified;
    std::optional<int> characterCountOriginal;
    std::optional<int> characterCountModified;
    std::optional<int> disjointReplacements;
    std::optional<bool> sameShapeReplacements;
    double typingInterval = 0;
    int typingIntervalCharacterCount = 0;
    bool selectedSuggestionInfo = false;
    QString availableProviders;
    std::optional<QString> skuPlan;
    std::optional<QString> skuType;
    std::optional<bool> renameCreated;
    std::optional<double> renameDuration;
    std::optional<bool> renameTimedOut;
    std::optional<int> renameDroppedOtherEdits;
    std::optional<int> renameDroppedRenameEdits;
    std::optional<QString> editKind;
    std::optional<bool> longDistanceHintVisible;
    std::optional<double> longDistanceHintDistance;
    std::optional<bool> isForAnotherDocument;
};

// ==================== signature help 组（对位 languages.ts:1263-1352） ====================

// ==================== paste / drop 组（对位 languages.ts:1210-1257, 2686-2718） ====================

// 对位 languages.ts:2686 DropYieldTo。
struct DropYieldTo
{
    QString kind;
    QString mimeType;
};

// 对位 languages.ts:1222 DocumentPasteTriggerKind。
enum class DocumentPasteTriggerKind
{
    Automatic = 0,
    PasteAs = 1,
};

// 对位 languages.ts:1210 DocumentPasteEdit。
struct DocumentPasteEdit
{
    QString title;
    QString kind;
    std::optional<QString> handledMimeType;
    QList<DropYieldTo> yieldTo;
    QVariant insertText;
    QVariant additionalEdit;
};

// 对位 languages.ts:1230 DocumentPasteContext。
struct DocumentPasteContext
{
    std::optional<QString> only;
    DocumentPasteTriggerKind triggerKind = DocumentPasteTriggerKind::Automatic;
};

// 对位 languages.ts:1238 DocumentPasteEditsSession。
struct DocumentPasteEditsSession
{
    QList<DocumentPasteEdit> edits;
};

// 对位 languages.ts:1246 DocumentPasteEditProvider。
class DocumentPasteEditProvider
{
public:
    virtual ~DocumentPasteEditProvider() = default;
    virtual std::optional<QString> id() const { return std::nullopt; }
    virtual QStringList copyMimeTypes() const = 0;
    virtual QStringList pasteMimeTypes() const = 0;
    virtual DocumentPasteEditsSession provideDocumentPasteEdits(const OutlineTarget &target,
                                                                const QList<core::Range> &ranges,
                                                                const DocumentPasteContext &context) = 0;
    virtual DocumentPasteEdit resolveDocumentPasteEdit(const DocumentPasteEdit &edit) { return edit; }
};

// 对位 languages.ts:2691 DocumentDropEdit。
struct DocumentDropEdit
{
    QString title;
    std::optional<QString> kind;
    std::optional<QString> handledMimeType;
    QList<DropYieldTo> yieldTo;
    QVariant insertText;
    QVariant additionalEdit;
};

// 对位 languages.ts:2703 DocumentDropEditsSession。
struct DocumentDropEditsSession
{
    QList<DocumentDropEdit> edits;
};

// 对位 languages.ts:2711 DocumentDropEditProvider。
class DocumentDropEditProvider
{
public:
    virtual ~DocumentDropEditProvider() = default;
    virtual std::optional<QString> id() const { return std::nullopt; }
    virtual QStringList dropMimeTypes() const { return {}; }
    virtual DocumentDropEditsSession provideDocumentDropEdits(const OutlineTarget &target,
                                                              const core::Position &position) = 0;
    virtual DocumentDropEdit resolveDocumentDropEdit(const DocumentDropEdit &edit) { return edit; }
};

// ==================== code action 组（对位 languages.ts:1144-1205） ====================

// 对位 languages.ts:1169 CodeActionList。
struct CodeActionList
{
    QList<QVariant> actions;
};

// ==================== location / highlight 组（对位 languages.ts:1357-1590） ====================

// 对位 languages.ts:1357 DocumentHighlightKind。
enum class DocumentHighlightKind
{
    Text,
    Read,
    Write
};

// 对位 languages.ts:1376 DocumentHighlight。
struct DocumentHighlight
{
    core::IRange range;
    std::optional<DocumentHighlightKind> kind;
};

// 对位 languages.ts:1390 MultiDocumentHighlight。
struct MultiDocumentHighlight
{
    QVariant uri;
    QList<DocumentHighlight> highlights;
};

// 对位 languages.ts:1406 DocumentHighlightProvider（签名承载，函数名对位）。
class DocumentHighlightProvider
{
public:
    virtual ~DocumentHighlightProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<DocumentHighlight> provideDocumentHighlights(const OutlineTarget &target, int line, int column) = 0;
};

// 对位 languages.ts:1417 MultiDocumentHighlightProvider。
class MultiDocumentHighlightProvider
{
public:
    virtual ~MultiDocumentHighlightProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<MultiDocumentHighlight> provideMultiDocumentHighlights(const OutlineTarget &primary, int line,
                                                                         int column,
                                                                         const QList<OutlineTarget> &otherModels) = 0;
};

// 对位 languages.ts:1490 Location。
struct Location
{
    QVariant uri;
    core::IRange range;
};

// 对位 languages.ts:1544 Definition（联合，Location | Location[] | LocationLink[]）。
using Definition = std::variant<Location, QList<Location>, QList<QVariant>>;

// 对位 languages.ts:2206 NewSymbolNameTag。
enum class NewSymbolNameTag
{
    AIGenerated = 1
};

// 对位 languages.ts:2210 NewSymbolNameTriggerKind。
enum class NewSymbolNameTriggerKind
{
    Invoke = 0,
    Automatic = 1,
};

// 对位 languages.ts:2215 NewSymbolName。
struct NewSymbolName
{
    QString newSymbolName;
    QList<NewSymbolNameTag> tags;
};

// 对位 languages.ts:2220 NewSymbolNamesProvider。
class NewSymbolNamesProvider
{
public:
    virtual ~NewSymbolNamesProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual bool supportsAutomaticNewSymbolNamesTriggerKind() const { return false; }
    virtual QList<NewSymbolName> provideNewSymbolNames(const OutlineTarget &target, const core::IRange &range,
                                                       NewSymbolNameTriggerKind triggerKind) = 0;
};

// 对位 languages.ts:2193 Rejection。
struct Rejection
{
    std::optional<QString> rejectReason;
};

// ==================== structural diff 组（对位 languages.ts:1777-1842） ====================

// 对位 languages.ts:1777 DiffTextChange。
struct DiffTextChange
{
    core::IRange originalRange;
    core::IRange modifiedRange;
};

// 对位 languages.ts:1783 StructuralDiffContext。
struct StructuralDiffContext
{
    QList<DiffTextChange> changes;
};

// 对位 languages.ts:1788 StructuralDiffItem。
struct StructuralDiffItem
{
    QString name;
    std::optional<QString> detail;
    SymbolKind kind = SymbolKind::File;
    core::IRange range;
    std::optional<core::IRange> selectionRange;
};

// 对位 languages.ts:1797 StructuralDiffClassification。
enum class StructuralDiffClassification
{
    Declaration = 1,
    Header = 2,
    Implementation = 3,
    Dependency = 4,
    Other = 5,
};

// 对位 languages.ts:1806 StructuralDiffTag。
enum class StructuralDiffTag
{
    Test = 1,
};

// 对位 languages.ts:1811 StructuralDiffCoverage。
struct StructuralDiffCoverage
{
    int textChangeIndex = 0;
    core::IRange range;
    StructuralDiffClassification classification = StructuralDiffClassification::Other;
    QList<StructuralDiffTag> tags;
};

struct StructuralDiffNode;

// 对位 languages.ts:1819 StructuralDiffNode。
struct StructuralDiffNode
{
    QString id;
    std::optional<StructuralDiffItem> originalItem;
    std::optional<StructuralDiffItem> modifiedItem;
    QList<StructuralDiffCoverage> originalChanges;
    QList<StructuralDiffCoverage> modifiedChanges;
    QList<StructuralDiffNode> children;
};

// 对位 languages.ts:1829 StructuralDiff。
struct StructuralDiff
{
    StructuralDiffNode root;
    bool isIncomplete = false;
};

// 对位 languages.ts:1835 StructuralDiffResult。
struct StructuralDiffResult
{
    StructuralDiffNode root;
    bool isIncomplete = false;
    StructuralDiffContext context;
};

// 对位 languages.ts:1840 StructuralDiffProvider。
class StructuralDiffProvider
{
public:
    virtual ~StructuralDiffProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual StructuralDiffResult provideStructuralDiff(const OutlineTarget &original, const OutlineTarget &modified,
                                                       const StructuralDiffContext &context) = 0;
};

// ==================== SymbolTag（对位 languages.ts:1663） ====================

enum class SymbolTag
{
    Deprecated = 1,
};

// ==================== formatting 组（对位 languages.ts:1867-1948） ====================

// 对位 languages.ts:1867 FormattingOptions。
struct FormattingOptions
{
    int tabSize = 4;
    bool insertSpaces = true;
};

// 对位 languages.ts:1945 IInplaceReplaceSupportResult。
struct IInplaceReplaceSupportResult
{
    QString value;
    core::IRange range;
};

// ==================== color 组（对位 languages.ts:2000-2047） ====================

// 对位 languages.ts:2000 IColorPresentation。
struct IColorPresentation
{
    QString label;
    QVariant textEdit;
    QList<QVariant> additionalTextEdits;
};

// 对位 languages.ts:2022 IColorInformation。
struct IColorInformation
{
    core::IRange range;
    QVariant color;
};

// 对位 languages.ts:2038 DocumentColorProvider。
class DocumentColorProvider
{
public:
    virtual ~DocumentColorProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<IColorInformation> provideDocumentColors(const OutlineTarget &target) = 0;
    virtual QList<IColorPresentation> provideColorPresentations(const OutlineTarget &target,
                                                                const IColorInformation &colorInfo) = 0;
};

// ==================== folding 组（对位 languages.ts:2060-2139） ====================

// 对位 languages.ts:2060 FoldingContext。
struct FoldingContext
{
};

// 对位 languages.ts:2083 FoldingRange。
struct FoldingRange
{
    int start = 0;
    int end = 0;
    QString kind;
};

// 对位 languages.ts:2103 FoldingRangeKind（静态常量类，用值承载）。
struct FoldingRangeKind
{
    QString value;
    static FoldingRangeKind comment() { return FoldingRangeKind{QStringLiteral("comment")}; }
    static FoldingRangeKind imports() { return FoldingRangeKind{QStringLiteral("imports")}; }
    static FoldingRangeKind region() { return FoldingRangeKind{QStringLiteral("region")}; }
};

// 对位 languages.ts:2065 FoldingRangeProvider。
class FoldingRangeProvider
{
public:
    virtual ~FoldingRangeProvider() = default;
    virtual std::optional<QString> id() const { return std::nullopt; }
    virtual foundation::Event<void> onDidChange() const { return foundation::eventNoneVoid(); }
    virtual QList<FoldingRange> provideFoldingRanges(const OutlineTarget &target, const FoldingContext &context) = 0;
};

// ==================== selection range（对位 languages.ts:2049-2058） ====================

struct SelectionRange
{
    core::IRange range;
};

class SelectionRangeProvider
{
public:
    virtual ~SelectionRangeProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<QList<SelectionRange>> provideSelectionRanges(const OutlineTarget &target,
                                                                const QList<core::Position> &positions) = 0;
};

// ==================== workspace edit 组（对位 languages.ts:2142-2204） ====================

struct WorkspaceEditMetadata
{
    bool needsConfirmation = false;
    QString label;
    std::optional<QString> description;
    QVariant iconPath;
};

struct WorkspaceFileEditOptions
{
    std::optional<bool> overwrite;
    std::optional<bool> ignoreIfNotExists;
    std::optional<bool> ignoreIfExists;
    std::optional<bool> recursive;
    std::optional<bool> copy;
    std::optional<bool> folder;
    std::optional<bool> skipTrashBin;
    std::optional<int> maxSize;
    QVariant contents;
};

struct IWorkspaceFileEdit
{
    QVariant oldResource;
    QVariant newResource;
    std::optional<WorkspaceFileEditOptions> options;
    std::optional<WorkspaceEditMetadata> metadata;
};

struct IWorkspaceTextEdit
{
    QVariant resource;
    QVariant textEdit;
    std::optional<int> versionId;
    std::optional<WorkspaceEditMetadata> metadata;
};

struct WorkspaceEdit
{
    QList<QVariant> edits;
};

struct ICustomEdit
{
    QVariant resource;
    std::optional<WorkspaceEditMetadata> metadata;
};

// ==================== inlay hint 组（对位 languages.ts:2502-2535） ====================

enum class InlayHintKind
{
    Type = 1,
    Parameter = 2,
};

struct InlayHintLabelPart
{
    QString label;
    QVariant tooltip;
    QVariant command;
    std::optional<Location> location;
};

struct InlayHint
{
    QVariant label;
    QVariant tooltip;
    QList<QVariant> textEdits;
    core::Position position;
    std::optional<InlayHintKind> kind;
    bool paddingLeft = false;
    bool paddingRight = false;
};

struct InlayHintList
{
    QList<InlayHint> hints;
};

class InlayHintsProvider
{
public:
    virtual ~InlayHintsProvider() = default;
    virtual QString displayName() const { return QString(); }
    virtual foundation::Event<void> onDidChangeInlayHints() const { return foundation::eventNoneVoid(); }
    virtual InlayHintList provideInlayHints(const OutlineTarget &target, const core::Range &range) = 0;
    virtual InlayHint resolveInlayHint(const InlayHint &hint) { return hint; }
};

// ==================== semantic tokens 组（对位 languages.ts:2537-2569） ====================

struct SemanticTokensLegend
{
    QList<QString> tokenTypes;
    QList<QString> tokenModifiers;
};

struct SemanticTokens
{
    std::optional<QString> resultId;
    QList<uint32_t> data;
};

struct SemanticTokensEdit
{
    int start = 0;
    int deleteCount = 0;
    std::optional<QList<uint32_t>> data;
};

struct SemanticTokensEdits
{
    std::optional<QString> resultId;
    QList<SemanticTokensEdit> edits;
};

class DocumentSemanticTokensProvider
{
public:
    virtual ~DocumentSemanticTokensProvider() = default;
    virtual foundation::Event<void> onDidChange() const { return foundation::eventNoneVoid(); }
    virtual SemanticTokensLegend getLegend() const = 0;
    virtual QVariant provideDocumentSemanticTokens(const OutlineTarget &target, const QString &lastResultId) = 0;
    virtual void releaseDocumentSemanticTokens(const QString &resultId) { Q_UNUSED(resultId); }
};

class DocumentRangeSemanticTokensProvider
{
public:
    virtual ~DocumentRangeSemanticTokensProvider() = default;
    virtual foundation::Event<void> onDidChange() const { return foundation::eventNoneVoid(); }
    virtual SemanticTokensLegend getLegend() const = 0;
    virtual SemanticTokens provideDocumentRangeSemanticTokens(const OutlineTarget &target,
                                                              const core::Range &range) = 0;
};

// ==================== tokenization registry 组（对位 languages.ts:2574-2666） ====================

struct ITokenizationSupportChangedEvent
{
    QList<QString> changedLanguages;
    bool changedColorMap = false;
};

// clang-format off
template <typename TSupport>
struct ILazyTokenizationSupport
// clang-format on
{
    virtual ~ILazyTokenizationSupport() = default;
    virtual TSupport tokenizationSupport() const = 0;
};

// clang-format off
template <typename TSupport>
class LazyTokenizationSupport
// clang-format on
{
public:
    explicit LazyTokenizationSupport(std::function<TSupport()> createSupport)
        : m_createSupport(std::move(createSupport))
    {
    }
    TSupport tokenizationSupport() const { return m_createSupport(); }

private:
    std::function<TSupport()> m_createSupport;
};

// clang-format off
template <typename TSupport>
class ITokenizationRegistry
// clang-format on
{
public:
    virtual ~ITokenizationRegistry() = default;
    virtual void handleChange(const QList<QString> &languageIds) = 0;
    virtual TSupport getOrCreate(const QString &languageId) = 0;
    virtual void setColorMap(const QList<QVariant> &colorMap) = 0;
};

// 对位 languages.ts:2676 ExternalUriOpenerPriority。
enum class ExternalUriOpenerPriority
{
    None = 0,
    Option = 1,
    Default = 2,
    Preferred = 3,
};

// ==================== comment 组（对位 languages.ts:2252-2482） ====================

struct CommentThreadTemplate
{
    int controllerHandle = 0;
    QString label;
    QVariant acceptInputCommand;
    QList<QVariant> additionalCommands;
    QVariant deleteCommand;
};

struct CommentInput
{
    QString value;
    QVariant uri;
};

struct CommentThreadRevealOptions
{
    bool preserveFocus = false;
    bool focusReply = false;
};

enum class CommentThreadCollapsibleState
{
    Collapsed = 0,
    Expanded = 1
};

enum class CommentThreadState
{
    Unresolved = 0,
    Resolved = 1
};

enum class CommentThreadApplicability
{
    Current = 0,
    Outdated = 1
};

struct CommentAuthorInformation
{
    QString name;
    QVariant iconPath;
};

struct CommentReaction
{
    std::optional<QString> label;
    QVariant iconPath;
    std::optional<int> count;
    bool hasReacted = false;
    bool canEdit = false;
    QList<QString> reactors;
};

struct CommentOptions
{
    std::optional<QString> prompt;
    std::optional<QString> placeHolder;
};

enum class CommentMode
{
    Editing = 0,
    Preview = 1
};

enum class CommentState
{
    Published = 0,
    Draft = 1
};

struct Comment
{
    int uniqueIdInThread = 0;
    QVariant body;
    QString userName;
    QVariant userIconPath;
    std::optional<QString> contextValue;
    QList<CommentReaction> commentReactions;
    std::optional<QString> label;
    std::optional<CommentMode> mode;
    std::optional<CommentState> state;
    std::optional<QString> timestamp;
};

struct CommentingRangeResourceHint
{
    QList<QString> schemes;
};

struct CommentingRanges
{
    QVariant resource;
    QList<core::IRange> ranges;
    bool fileComments = false;
    std::optional<bool> showRangeBar;
};

struct PendingComment
{
    QString body;
    core::Position cursor;
};

struct PendingCommentThread
{
    std::optional<core::IRange> range;
    QVariant uri;
    QString uniqueOwner;
    bool isReply = false;
    PendingComment comment;
};

// clang-format off
template <typename T>
struct CommentThread
// clang-format on
{
    int commentThreadHandle = 0;
    int controllerHandle = 0;
    std::optional<QString> extensionId;
    QString threadId;
    std::optional<QString> resource;
    std::optional<T> range;
    std::optional<QString> label;
    std::optional<QString> contextValue;
    QList<Comment> comments;
    std::optional<CommentThreadCollapsibleState> collapsibleState;
    std::optional<CommentThreadCollapsibleState> initialCollapsibleState;
    std::optional<CommentThreadState> state;
    std::optional<CommentThreadApplicability> applicability;
    QVariant canReply;
    std::optional<CommentInput> input;
    bool isDisposed = false;
    bool isTemplate = false;
};

// clang-format off
template <typename T>
struct AddedCommentThread
// clang-format on
{
    CommentThread<T> thread;
    std::optional<QString> editorId;
};

// clang-format off
template <typename T>
struct CommentThreadChangedEvent
// clang-format on
{
    QList<PendingCommentThread> pending;
    QList<AddedCommentThread<T>> added;
    QList<CommentThread<T>> removed;
    QList<CommentThread<T>> changed;
};

struct CommentWidget
{
    CommentThread<core::IRange> commentThread;
    std::optional<Comment> comment;
    QString input;
};

struct CommentInfo
{
    std::optional<QString> extensionId;
    QList<CommentThread<core::IRange>> threads;
    QList<PendingCommentThread> pendingCommentThreads;
    CommentingRanges commentingRanges;
};

// ==================== formatting provider 组（归位自 formatting.h，对位 languages.ts） ====================

// 对位 languages.ts TextEdit（range + newText）。
struct TextEdit
{
    core::IRange range;
    QString newText;
};

// 对位 DocumentFormattingEditProvider：全文档格式化。
class DocumentFormattingEditProvider
{
public:
    virtual ~DocumentFormattingEditProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<TextEdit> provideDocumentFormattingEdits(const OutlineTarget &target) = 0;
};

// 对位 DocumentRangeFormattingEditProvider：选区格式化。
class DocumentRangeFormattingEditProvider
{
public:
    virtual ~DocumentRangeFormattingEditProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<TextEdit> provideDocumentRangeFormattingEdits(const OutlineTarget &target,
                                                                const core::Range &range) = 0;
};

// 对位 languages.ts OnTypeFormattingEditProvider（:2040 系）：
// 打字触发格式化（provider 逐字符消费，triggerCharacters 收敛为空 = 全字符面）。
class OnTypeFormattingEditProvider
{
public:
    virtual ~OnTypeFormattingEditProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<TextEdit> provideOnTypeFormattingEdits(const OutlineTarget &target, int line1, int column1,
                                                         QChar ch) = 0;
};

// ==================== provider 契约组（归位自 languageProviders.h，对位 languages.ts） ====================

// 对位 languages.ts LocationLink（:343）：uri + range + targetSelectionRange。
struct LocationLink
{
    QString uri;
    core::IRange range; // 目标全范围（对位 targetRange）
    core::IRange targetSelectionRange;
    core::IRange originSelectionRange; // 可选（默认空 = 未设置）
    bool hasOriginSelectionRange = false;
    bool hasTargetSelectionRange = false; // 载体差异：languages::Range 无空值面 → 显式标志
};

// 对位 languages.ts DefinitionProvider（:380 系）。
class DefinitionProvider
{
public:
    virtual ~DefinitionProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<LocationLink> provideDefinition(const OutlineTarget &target, int line1, int column1) = 0;
};

// 对位 languages.ts DeclarationProvider（:395 系）。
class DeclarationProvider
{
public:
    virtual ~DeclarationProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<LocationLink> provideDeclaration(const OutlineTarget &target, int line1, int column1) = 0;
};

// 对位 languages.ts ImplementationProvider（:410 系）。
class ImplementationProvider
{
public:
    virtual ~ImplementationProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<LocationLink> provideImplementation(const OutlineTarget &target, int line1, int column1) = 0;
};

// 对位 languages.ts TypeDefinitionProvider（:425 系）。
class TypeDefinitionProvider
{
public:
    virtual ~TypeDefinitionProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<LocationLink> provideTypeDefinition(const OutlineTarget &target, int line1, int column1) = 0;
};

// 对位 languages.ts ReferenceContext（:440 系）。
struct ReferenceContext
{
    bool includeDeclaration = true;
};

// 对位 languages.ts ReferenceProvider（:445 系）。
class ReferenceProvider
{
public:
    virtual ~ReferenceProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<LocationLink> provideReferences(const OutlineTarget &target, int line1, int column1,
                                                  const ReferenceContext &context) = 0;
};

// 对位 languages.ts ILink（:2495）。
struct ILink
{
    core::IRange range;
    QString url; // 对位 URI | string → QString
    QString tooltip;
    bool hasUrl = false; // 对位 url 可选（resolveLink 延迟解析）
};

// 对位 languages.ts ILinksList（:2510）。
struct ILinksList
{
    QList<ILink> links;
};

// 对位 languages.ts LinkProvider（:2515）。
class LinkProvider
{
public:
    virtual ~LinkProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual ILinksList provideLinks(const OutlineTarget &target) = 0;
    // 对位 resolveLink?: 可选延迟解析；默认未实现（返回 false）。
    virtual bool resolveLink(ILink &) { return false; }
};

// 对位 languages.ts LinkedEditingRanges（:2440）：ranges + wordPattern。
struct LinkedEditingRanges
{
    QList<core::IRange> ranges;
    QString wordPattern; // 本仓以正则字符串承载（QRegularExpression 使用方解析）
    bool hasWordPattern = false;
};

// 对位 languages.ts LinkedEditingRangeProvider（:2455）。
class LinkedEditingRangeProvider
{
public:
    virtual ~LinkedEditingRangeProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual LinkedEditingRanges provideLinkedEditingRanges(const OutlineTarget &target, int line1, int column1) = 0;
};

// 对位 languages.ts RenameLocation（:2130）。
struct RenameLocation
{
    core::IRange range;
    QString text;
};

// 对位 languages.ts RenameProvider（:2150）。prepareRename 可选（默认未实现）。
class RenameProvider
{
public:
    virtual ~RenameProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QList<RenameLocation> provideRenameEdits(const OutlineTarget &target, int line1, int column1,
                                                     const QString &newName) = 0;
    // 对位 prepareRename?: 返回 false = 该位置不可重命名。
    virtual bool prepareRename(const OutlineTarget &, int, int, core::IRange &) { return false; }
};

// 对位 languages.ts SignatureHelpTriggerKind（:1260）。
enum class SignatureHelpTriggerKind
{
    Invoke = 1,
    TriggerCharacter = 2,
    ContentChange = 3,
};

// 对位 languages.ts SignatureHelpContext（:1270）。
struct SignatureHelpContext
{
    SignatureHelpTriggerKind triggerKind = SignatureHelpTriggerKind::Invoke;
    QString triggerCharacter;
    bool isRetrigger = false;
    int activeSignatureHelpActiveSignature = 0; // 对位 activeSignatureHelp?.activeSignature
    bool hasActiveSignatureHelp = false;
};

// 对位 languages.ts ParameterInformation（:1300）。
struct ParameterInformation
{
    QString label;
    QString documentation;
};

// 对位 languages.ts SignatureInformation（:1330）。
struct SignatureInformation
{
    QString label;
    QString documentation;
    QList<ParameterInformation> parameters;
    int activeParameter = -1; // 对位 activeParameter?: 可选（-1 = 未设置）
};

// 对位 languages.ts SignatureHelp（:1370）。
struct SignatureHelp
{
    QList<SignatureInformation> signatures;
    int activeSignature = 0;
    int activeParameter = 0;
};

// 对位 languages.ts SignatureHelpProvider（:1390）。
class SignatureHelpProvider
{
public:
    virtual ~SignatureHelpProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QStringList triggerCharacters() const { return {}; }
    virtual QStringList retriggerCharacters() const { return {}; }
    virtual bool provideSignatureHelp(const OutlineTarget &target, int line1, int column1,
                                      const SignatureHelpContext &context, SignatureHelp &out) = 0;
};

// 对位 languages.ts CodeActionKind（:780）：值承载（value 字符串层级，'quickfix'/'refactor'/…）。
class CodeActionKind
{
public:
    static CodeActionKind QuickFix() { return CodeActionKind(QStringLiteral("quickfix")); }
    static CodeActionKind Refactor() { return CodeActionKind(QStringLiteral("refactor")); }
    static CodeActionKind RefactorExtract() { return CodeActionKind(QStringLiteral("refactor.extract")); }
    static CodeActionKind RefactorInline() { return CodeActionKind(QStringLiteral("refactor.inline")); }
    static CodeActionKind RefactorMove() { return CodeActionKind(QStringLiteral("refactor.move")); }
    static CodeActionKind RefactorRewrite() { return CodeActionKind(QStringLiteral("refactor.rewrite")); }
    static CodeActionKind Source() { return CodeActionKind(QStringLiteral("source")); }
    static CodeActionKind SourceOrganizeImports() { return CodeActionKind(QStringLiteral("source.organizeImports")); }
    static CodeActionKind SourceFixAll() { return CodeActionKind(QStringLiteral("source.fixAll")); }
    static CodeActionKind Notebook() { return CodeActionKind(QStringLiteral("notebook")); }

    explicit CodeActionKind(QString value) : m_value(std::move(value)) {}
    const QString &value() const { return m_value; }

    // 对位 contains（:800）：kind 前缀层级包含（'refactor' contains 'refactor.extract'）。
    bool contains(const CodeActionKind &other) const
    {
        return m_value == other.m_value || other.m_value.startsWith(m_value + QLatin1Char('.'));
    }
    // 对位 intersects（:810）。
    bool intersects(const CodeActionKind &other) const { return contains(other) || other.contains(*this); }

private:
    QString m_value;
};

// 对位 languages.ts CodeActionTriggerType（:840）。
enum class CodeActionTriggerType
{
    Invoke = 1,
    Auto = 2,
};

// 对位 languages.ts CodeActionContext（:850）。
struct CodeActionContext
{
    QString only; // 对位 only?: CodeActionKind | undefined → 值字符串（空 = 不限）
    CodeActionTriggerType trigger = CodeActionTriggerType::Invoke;
    QList<QString> diagnostics; // 对位 diagnostics: Diagnostic[] → 消息串承载（本仓 markers 面为消息）
};

// 对位 languages.ts CodeAction（:900）。
struct CodeAction
{
    QString title;
    CodeActionKind kind = CodeActionKind::QuickFix();
    QList<TextEdit> edit; // 对位 edit?: WorkspaceEdit → 单文档 TextEdit[]
    QList<QString> diagnostics;
    bool isPreferred = false;
    bool isAI = false;    // 对位 isAI?（:1151）：AI 来源 action，供 hasAIFix/allAIFixes
    QString disabled;     // 对位 disabled?（:1152）：非空 = 禁用，供 validActions 过滤
    bool hasEdit = false; // 对位 edit 可选（无 edit = 仅命令类 action）
};

// 对位 languages.ts CodeActionProvider（:930）。
class CodeActionProvider
{
public:
    virtual ~CodeActionProvider() = default;
    virtual QStringList languageIds() const = 0;
    // 对位 providedCodeActionKinds?: 可选（空 = 不声明）。
    virtual QList<CodeActionKind> providedCodeActionKinds() const { return {}; }
    virtual QList<CodeAction> provideCodeActions(const OutlineTarget &target, const core::Range &range,
                                                 const CodeActionContext &context) = 0;
};

// 对位 languages.ts Hover（:2780）：contents 承载为字符串列表（IMarkdownString → 文本）。
struct Hover
{
    QStringList contents;
    core::IRange range; // 可选（空 range = 未设置）
    bool hasRange = false;
};

// 对位 languages.ts HoverProvider（:2800）。
class HoverProvider
{
public:
    virtual ~HoverProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual bool provideHover(const OutlineTarget &target, int line1, int column1, Hover &out) = 0;
};

// 对位 languages.ts CompletionItemKind（:1580，顺序即值域，禁止重排）。
enum class CompletionItemKind
{
    Text = 0,
    Method,
    Function,
    Constructor,
    Field,
    Variable,
    Class,
    Interface,
    Module,
    Property,
    Unit,
    Value,
    Enum,
    Keyword,
    Snippet,
    Color,
    File,
    Reference,
    Folder,
    EnumMember,
    Constant,
    Struct,
    Event,
    Operator,
    TypeParameter,
    User,
    Issue,
};

// 对位 languages.ts CompletionItemTag（:1640）。
enum class CompletionItemTag
{
    Deprecated = 1,
};

// 对位 languages.ts CompletionTriggerKind（:1650）。
enum class CompletionTriggerKind
{
    Invoke = 0,
    TriggerCharacter = 1,
    TriggerForIncompleteCompletions = 2,
};

// 对位 languages.ts CompletionContext（:1660）。
struct CompletionContext
{
    CompletionTriggerKind triggerKind = CompletionTriggerKind::Invoke;
    QString triggerCharacter;
};

// 对位 languages.ts CompletionItem（:1680）。
struct CompletionItem
{
    QString label;
    CompletionItemKind kind = CompletionItemKind::Text;
    QString detail;
    QString documentation;
    QString sortText;
    QString filterText;
    QString insertText;
    core::IRange range;    // 默认由 suggest.ts word 区间回填（见 suggest 单元）
    bool hasRange = false; // 载体差异：languages::Range 无空值面 → 显式标志
    bool deprecated = false;
    QStringList tags; // 对位 tags?: ReadonlyArray<CompletionItemTag>
    bool commitCharactersSet = false;
    QString commitCharacters;
    bool preselect = false; // 对位 languages.ts CompletionItem.preselect?: boolean
    int score = 0;          // 载体差异：基准 CompletionItem.score: FuzzyScore 由 completionModel
                            // 填充（suggest.ts :66 非契约字段但被 memory/inline 消费）→ int 承载
};

// 对位 languages.ts CompletionList（:1860）。
struct CompletionList
{
    bool isIncomplete = false;
    QList<CompletionItem> suggestions;
};

// 对位 languages.ts CompletionItemProvider（:1880）。
class CompletionItemProvider
{
public:
    virtual ~CompletionItemProvider() = default;
    virtual QStringList languageIds() const = 0;
    virtual QStringList triggerCharacters() const { return {}; }
    virtual CompletionList provideCompletionItems(const OutlineTarget &target, int line1, int column1,
                                                  const CompletionContext &context) = 0;
};

// 对位 languages.ts :741 InlineCompletionTriggerKind。
enum class InlineCompletionTriggerKind
{
    Automatic = 0, // 编辑中自动触发（单条即可）
    Explicit = 1,  // 用户手势显式触发（多条可循环）
};

// 对位 :767 InlineCompletionContext（载体收敛：triggerKind + selectedSuggestionInfo 三元）。
struct InlineCompletionContext
{
    InlineCompletionTriggerKind triggerKind = InlineCompletionTriggerKind::Automatic;
    bool hasSelectedSuggestionInfo = false;    // 对位 selectedSuggestionInfo?: SelectedSuggestionInfo
    core::Position selectedSuggestionPosition; // 载体差异：SelectedSuggestionInfo 位置二元
};

// 对位 :836 InlineCompletion（insertText/snippet 二态 + range + command 收敛）。
struct InlineCompletion
{
    QString insertText;
    bool isSnippet = false; // 对位 insertText: { snippet } 二态
    core::IRange range;     // 对位 range?: IRange（同必须行内语义）
    bool hasRange = false;
    QString commandId; // 对位 command?: Command → id 承载
};

// 对位 :1000 系 InlineCompletions<T> 集合面。
struct InlineCompletions
{
    QList<InlineCompletion> items;
};

// 对位 :975 系 InlineCompletionsProvider（provideInlineCompletions /
// handleItemDidShow / disposeInlineCompletions 三方法面）。
class InlineCompletionsProvider
{
public:
    virtual ~InlineCompletionsProvider() = default;
    virtual QStringList languageIds() const { return {QStringLiteral("*")}; } // 对位 selector '*'
    virtual InlineCompletions provideInlineCompletions(const OutlineTarget &target, int line1, int column1,
                                                       const InlineCompletionContext &context) = 0;
    virtual void handleItemDidShow(const InlineCompletions &completions, int index)
    {
        Q_UNUSED(completions);
        Q_UNUSED(index);
    }
    virtual void disposeInlineCompletions(const InlineCompletions &completions) { Q_UNUSED(completions); }
};

// 对位 languages.ts:1322 SignatureHelpResult（依赖 SignatureHelp，置于 provider 组后）。
struct SignatureHelpResult
{
    SignatureHelp value;
};

// 对位 languages.ts:1974 IColor（RGBA 范围 [0-1]，与 platform/extensions 的同名色声明不同概念）。
struct IColor
{
    double red = 0;
    double green = 0;
    double blue = 0;
    double alpha = 0;
};

// 对位 languages.ts:2225 Command（数据契约 id/title/tooltip?/arguments?）。
// 与 editorExtensions.ts:104 的同名抽象动作类 Command 语义不同，置于独立 namespace 避免冲突。
namespace languagests {

struct Command
{
    QString id;
    QString title;
    std::optional<QString> tooltip;
    QVariantList arguments;

    // 对位 languages.ts:2240 Command.is(obj)。
    static bool isCommand(const Command &obj) { return !obj.id.isEmpty() && !obj.title.isEmpty(); }
};

} // namespace languagests

} // namespace nextpilot::plotscope::editor