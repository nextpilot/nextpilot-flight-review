#pragma once

// languageProviders.h —— 对位 VSCode `editor/common/languages.ts` 剩余语言特性 provider
// 契约子集（1.148.0）+ `editor/common/languageFeatureRegistry.ts` 的注册表模板。
//
// 基准出处（languages.ts 特性区块，1.148.0）：
//   ILink/LinkProvider（:2479-2530 系）、LinkedEditingRangeProvider（:2430 系）、
//   RenameProvider（:2110 系）、SignatureHelp*（:1250-1400 系）、LocationLink +
//   Definition/Declaration/Implementation/TypeDefinition/Reference 五 provider（:290-460 系）、
//   CodeActionKind/CodeAction/CodeActionProvider（:740-980 系）、Hover/HoverProvider（:2760 系）、
//   CompletionItem*/CompletionList/CompletionItemProvider（:1560-1980 系）。
//
// 层级归属：契约属 common（基准就放在 editor/common/languages.ts）。formatting 子集已先行
// 分文件（common/languages/formatting.h，见其登记）；本文件承接其余 provider 契约，
// 分节承载（每节 = languages.ts 的一个特性区块），登记 vscode-dir-baseline。
//
// 与基准的差异（逐条登记）：
//   * ITextModel → OutlineTarget（uri + languageId + 源码字节），同 languages.h 先例。
//   * Promise → 同步返回；CancellationToken → 后置参数省略（本仓 provider 同步无取消点）。
//   * DocumentSelector → languageIds()（空 = '*'）。
//   * URI → QString（本仓 URI 承载先例）；WorkspaceEdit → QList<TextEdit>（单文档承载）。
//   * LanguageFeatureRegistry<T> 以模板承载（对位 languageFeatureRegistry.ts 的
//     ordered/all 语义：后注册优先，languageId 匹配）。

#include <QList>
#include <QString>
#include <QStringList>

#include "editor/common/core/position.h"

#include "editor/common/languages.h"
#include "editor/common/languages/formatting.h"

namespace nextpilot::plotscope::editor {

// ==================== LanguageFeatureRegistry<T>（对位 languageFeatureRegistry.ts） ====================

// 对位 LanguageFeatureRegistry<T>：有序 provider 表（后注册优先，基准 registry 语义：
// ordered() 把最后注册的排最前——"the most specific provider wins"）。
template <typename T> class LanguageFeatureRegistry
{
public:
    void registerProvider(T *provider) { m_providers.prepend(provider); }
    void unregisterProvider(T *provider) { m_providers.removeAll(provider); }

    // 对位 all(model)：languageId 匹配（provider 空表 = 不限）。
    QList<T *> allFor(const QString &languageId) const
    {
        QList<T *> out;
        for (T *p : m_providers)
        {
            const QStringList ids = p->languageIds();
            if (ids.isEmpty() || ids.contains(languageId))
                out.append(p);
        }
        return out;
    }

    // 对位 ordered(model)：all 的别名（基准 ordered 即按分排序后的 all；本仓无分值，同序）。
    QList<T *> orderedFor(const QString &languageId) const { return allFor(languageId); }

private:
    QList<T *> m_providers;
};

// ==================== LocationLink + 五类符号导航 provider（gotoSymbol 特性区块） ====================

// 对位 languages.ts LocationLink（:343）：uri + range + targetSelectionRange。
struct LocationLink
{
    QString uri;
    Range range; // 目标全范围（对位 targetRange）
    Range targetSelectionRange;
    Range originSelectionRange; // 可选（默认空 = 未设置）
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

// 五类注册表取用点（对位 ILanguageFeaturesService 的五个 registry 字段；单例承载）。
inline LanguageFeatureRegistry<DefinitionProvider> &definitionProviderRegistry()
{
    static LanguageFeatureRegistry<DefinitionProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}
inline LanguageFeatureRegistry<DeclarationProvider> &declarationProviderRegistry()
{
    static LanguageFeatureRegistry<DeclarationProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}
inline LanguageFeatureRegistry<ImplementationProvider> &implementationProviderRegistry()
{
    static LanguageFeatureRegistry<ImplementationProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}
inline LanguageFeatureRegistry<TypeDefinitionProvider> &typeDefinitionProviderRegistry()
{
    static LanguageFeatureRegistry<TypeDefinitionProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}
inline LanguageFeatureRegistry<ReferenceProvider> &referenceProviderRegistry()
{
    static LanguageFeatureRegistry<ReferenceProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 链接（links 特性区块，languages.ts :2479-2530 系） ====================

// 对位 languages.ts ILink（:2495）。
struct ILink
{
    Range range;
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

inline LanguageFeatureRegistry<LinkProvider> &linkProviderRegistry()
{
    static LanguageFeatureRegistry<LinkProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 联动编辑（linkedEditing 特性区块，languages.ts :2430 系） ====================

// 对位 languages.ts LinkedEditingRanges（:2440）：ranges + wordPattern。
struct LinkedEditingRanges
{
    QList<Range> ranges;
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

inline LanguageFeatureRegistry<LinkedEditingRangeProvider> &linkedEditingRangeProviderRegistry()
{
    static LanguageFeatureRegistry<LinkedEditingRangeProvider>
        registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 重命名（rename 特性区块，languages.ts :2110 系） ====================

// 对位 languages.ts RenameLocation（:2130）。
struct RenameLocation
{
    Range range;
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
    virtual bool prepareRename(const OutlineTarget &, int, int, Range &) { return false; }
};

inline LanguageFeatureRegistry<RenameProvider> &renameProviderRegistry()
{
    static LanguageFeatureRegistry<RenameProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 签名帮助（parameterHints 特性区块，languages.ts :1250-1400 系） ====================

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

inline LanguageFeatureRegistry<SignatureHelpProvider> &signatureHelpProviderRegistry()
{
    static LanguageFeatureRegistry<SignatureHelpProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 代码操作（codeAction 特性区块，languages.ts :740-980 系） ====================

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
    virtual QList<CodeAction> provideCodeActions(const OutlineTarget &target, const Range &range,
                                                 const CodeActionContext &context) = 0;
};

inline LanguageFeatureRegistry<CodeActionProvider> &codeActionProviderRegistry()
{
    static LanguageFeatureRegistry<CodeActionProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 悬停（hover 特性区块，languages.ts :2760 系） ====================

// 对位 languages.ts Hover（:2780）：contents 承载为字符串列表（IMarkdownString → 文本）。
struct Hover
{
    QStringList contents;
    Range range; // 可选（空 range = 未设置）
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

inline LanguageFeatureRegistry<HoverProvider> &hoverProviderRegistry()
{
    static LanguageFeatureRegistry<HoverProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 补全（suggest 特性区块，languages.ts :1560-1980 系） ====================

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
    Range range;           // 默认由 suggest.ts word 区间回填（见 suggest 单元）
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

inline LanguageFeatureRegistry<CompletionItemProvider> &completionItemProviderRegistry()
{
    static LanguageFeatureRegistry<CompletionItemProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

// ==================== 内联补全（inlineCompletions 特性区块，languages.ts :739-1000 系） ====================
// 对位基准 languages.ts InlineCompletionTriggerKind / InlineCompletionContext /
// InlineCompletion / InlineCompletionsProvider（内部面收敛：changeHint / modelInfo /
// providerOptions / 事件面不承载，登记）。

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
    bool hasSelectedSuggestionInfo = false; // 对位 selectedSuggestionInfo?: SelectedSuggestionInfo
    core::Position selectedSuggestionPosition; // 载体差异：SelectedSuggestionInfo 位置二元
};

// 对位 :836 InlineCompletion（insertText/snippet 二态 + range + command 收敛）。
struct InlineCompletion
{
    QString insertText;
    bool isSnippet = false;       // 对位 insertText: { snippet } 二态
    Range range;                  // 对位 range?: IRange（同必须行内语义）
    bool hasRange = false;
    QString commandId;            // 对位 command?: Command → id 承载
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
    virtual InlineCompletions provideInlineCompletions(const OutlineTarget &target,
                                                       int line1, int column1,
                                                       const InlineCompletionContext &context) = 0;
    virtual void handleItemDidShow(const InlineCompletions &completions, int index) { Q_UNUSED(completions); Q_UNUSED(index); }
    virtual void disposeInlineCompletions(const InlineCompletions &completions) { Q_UNUSED(completions); }
};

inline LanguageFeatureRegistry<InlineCompletionsProvider> &inlineCompletionsProviderRegistry()
{
    static LanguageFeatureRegistry<InlineCompletionsProvider> registry; // NOLINT(bugprone-throwing-static-initialization)
    return registry;
}

} // namespace nextpilot::plotscope::editor
