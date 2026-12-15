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
// 与基准的差异（已登记 tools/ci/vscode-dir-baseline.txt）：基准 languages.ts 是含 CodeLens、
// CompletionItem 等全部语言特性的单文件；本仓按特性分文件（CodeLens 契约已并入本文件，
// 模型侧在 contrib/codelens/browser/codelens.h），故本文件只是 languages.ts 的子集。
//
// 本仓承载说明（同 codeEditor.h 的"实现范围声明"范式）：
//   * ITextModel → OutlineTarget（uri + languageId + 源码字节）。基准 provider 拿模型读
//     行文本；本仓 ps_language_service 属语言层，不得反向依赖视图层 ICodeEditor，
//     故以目标文档投影替代，语义等价。
//   * Promise<DocumentSymbol[]> → 同步返回（C++ 无 Promise，见 §3.1 承载差异）。
//   * Range/Position 只保留行/列四元（无 UTF-16 offset 概念）。
//   * IDisposable 返回值 → register/unregister 成对（语言层无 service 容器可回收）。

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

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

// 对位基准 languages.ts:34 IRange（只保留行列四元）。
struct Range
{
    int startLineNumber = 1;
    int startColumn = 1;
    int endLineNumber = 1;
    int endColumn = 1;
};

// 对位基准 languages.ts:145 DocumentSymbol。children 承载层级（本仓 provider 目前只产顶层，
// 层级留给后续 LSP 接入，字段与基准同名同位）。
struct DocumentSymbol
{
    QString name;
    QString detail;
    SymbolKind kind = SymbolKind::Variable;
    Range range;
    Range selectionRange;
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
    Range range;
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
} // namespace nextpilot::plotscope::editor