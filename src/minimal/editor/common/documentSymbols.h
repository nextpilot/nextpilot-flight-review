#pragma once

// documentSymbols.h —— 对位 VSCode 的文档符号契约。
//
// 基准出处：
//   src/vs/editor/common/languages.ts          SymbolKind / DocumentSymbol / DocumentSymbolProvider
//   src/vs/editor/common/languageFeatureRegistry.ts  LanguageFeatureRegistry<DocumentSymbolProvider>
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

// 对位基准 languageFeatureRegistry.ts 的 LanguageFeatureRegistry<DocumentSymbolProvider>。
// 全局唯一实例（对位基准 DocumentSymbolProviderRegistry 的模块级单例）。
class DocumentSymbolProviderRegistry
{
public:
    static DocumentSymbolProviderRegistry &instance();

    void registerProvider(DocumentSymbolProvider *provider);
    void unregisterProvider(DocumentSymbolProvider *provider);

    // 对位 ordered(model)：按注册序返回该语言可用的 provider（selector 命中或空=不限）。
    QList<DocumentSymbolProvider *> ordered(const QString &languageId) const;

    QList<DocumentSymbolProvider *> all() const { return m_providers; }

private:
    QList<DocumentSymbolProvider *> m_providers;
};

} // namespace nextpilot::plotscope::editor
