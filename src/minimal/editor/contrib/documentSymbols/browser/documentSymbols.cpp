#include "editor/contrib/documentSymbols/browser/documentSymbols.h"

#include "editor/common/languages.h"

#include <QByteArray>
#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <algorithm>
#include <mutex>

namespace nextpilot::plotscope::editor {

// ==== 内置 provider 的逐行正则扫描（逐行扫描器，原 LineSymbolScanner 并入本文件）====
namespace {

// 符号作用域风格：声明符号 range 与 children 层级如何确定。
// 对位基准：VSCode 的 DocumentSymbolProvider 返回带完整 range/children 的符号树（多数由
// tree-sitter/LSP 提供）；本仓无语言服务器，用轻量扫描器模拟，需显式知道语言的分隔风格。
enum class SymbolScopeStyle
{
    None,       // 无作用域（如变量），range 仅声明行
    Braces,     // 花括号定界（C/C++/JS/TS）：从声明行的首个 '{' 配对到匹配的 '}'
    Indentation // 缩进定界（Python）：从声明行到下一个缩进不更深的非空行之前
};

// 一条声明规则：匹配到的第 1 个捕获组是符号名。
struct LineSymbolRule
{
    QRegularExpression pattern;
    SymbolKind kind;
    SymbolScopeStyle scope = SymbolScopeStyle::Braces;
};

// 对位基准 provider 的 provideDocumentSymbols：扫全文产顶层符号（最多 maxSymbols 条，
// 防止超大文件把面板拖垮；基准由 token 取消机制兜底，本仓用条数上限）。
QList<DocumentSymbol> scanLineSymbols(const QByteArray &source, const QList<LineSymbolRule> &rules,
                                      int maxSymbols = 500);

namespace {

// 花括号配对：从 startLine（1 基）所在行开始，跳过字符串/字符字面量与行注释/块注释，
// 找到与第一个 '{' 匹配的 '}' 所在行。返回闭合行号（1 基）；未找到返回 startLine。
int braceScopeEndLine(const QStringList &lines, int startLine)
{
    const int n = lines.size();
    // 只认声明行或紧邻下一行的 '{'：函数/类的左括号要么在本行、要么在下一行。
    // 若更远才遇到 '{'，那是别的语句的块（如 `sink(i);` 后的循环），不应算作本符号作用域。
    int openLine = -1;
    for (int probe = startLine - 1; probe <= startLine && probe < n; ++probe)
        if (lines.at(probe).contains(QLatin1Char('{')))
        {
            openLine = probe;
            break;
        }
    if (openLine < 0)
        return startLine;

    int depth = 0;
    bool seenOpen = false;
    bool inBlockComment = false;
    for (int i = openLine; i < n; ++i)
    {
        const QString &text = lines.at(i);
        const int len = text.size();
        int quote = 0; // 0=无, ' 或 " 表示字符串/字符字面量
        bool escaped = false;
        for (int c = 0; c < len; ++c)
        {
            const QChar ch = text.at(c);
            if (quote != 0)
            {
                if (escaped)
                {
                    escaped = false;
                    continue;
                }
                if (ch == QLatin1Char('\\'))
                {
                    escaped = true;
                    continue;
                }
                if (ch == QChar(quote))
                    quote = 0;
                continue;
            }
            if (inBlockComment)
            {
                if (ch == QLatin1Char('*') && c + 1 < len && text.at(c + 1) == QLatin1Char('/'))
                {
                    inBlockComment = false;
                    ++c;
                }
                continue;
            }
            // 行注释：本行余下部分忽略（但要让块注释状态保持）。
            if (ch == QLatin1Char('/') && c + 1 < len && text.at(c + 1) == QLatin1Char('/'))
                break;
            if (ch == QLatin1Char('/') && c + 1 < len && text.at(c + 1) == QLatin1Char('*'))
            {
                inBlockComment = true;
                ++c;
                continue;
            }
            if (ch == QLatin1Char('\'') || ch == QLatin1Char('"'))
            {
                quote = ch.unicode();
                continue;
            }
            if (ch == QLatin1Char('{'))
            {
                ++depth;
                seenOpen = true;
            }
            else if (ch == QLatin1Char('}'))
            {
                --depth;
                if (seenOpen && depth <= 0)
                    return i + 1;
            }
        }
    }
    return startLine;
}

// 缩进作用域结束行：从 startLine（1 基）往后，找第一条缩进不更深（<= baseIndent）
// 的非空、非纯注释行；其前一行即作用域末行。到文件末尾则取最后一行。
int indentationScopeEndLine(const QStringList &lines, int startLine)
{
    auto indentOf = [](const QString &text) {
        int i = 0;
        while (i < text.size() && (text.at(i) == QLatin1Char(' ') || text.at(i) == QLatin1Char('\t')))
            ++i;
        return i;
    };
    const QString &decl = lines.at(startLine - 1);
    const int baseIndent = indentOf(decl);
    const int n = lines.size();
    for (int i = startLine; i < n; ++i)
    {
        const QString &text = lines.at(i);
        const QString trimmed = text.trimmed();
        if (trimmed.isEmpty() || trimmed.startsWith(QLatin1Char('#')))
            continue;
        if (indentOf(text) <= baseIndent)
            return i; // 1 基行号 i+1 是新同级符号，故末行为 i
    }
    return n;
}

// 依据 range 区间包含关系建立 children：把每个符号挂到覆盖它的、最紧的直接父符号。
// 符号按起始行升序排列。用栈按 endLine 收缩求 parent 索引，再从后往前组装子树
// （子节点起始行更大、先处理），避免值语义下副本不同步导致丢失深层 children。
void nestSymbols(QList<DocumentSymbol> &symbols)
{
    const int n = symbols.size();
    if (n == 0)
        return;

    QList<int> parent(n, -1);
    QList<int> stack; // 当前祖先链的索引（按范围嵌套）
    for (int i = 0; i < n; ++i)
    {
        const int start = symbols.at(i).range.startLineNumber;
        while (!stack.isEmpty() && symbols.at(stack.last()).range.endLineNumber < start)
            stack.removeLast();
        if (!stack.isEmpty())
            parent[i] = stack.last();
        stack.append(i);
    }

    // 从后往前：子符号的 children 已组装完毕，整棵子树挂到父符号。
    for (int i = n - 1; i >= 0; --i)
    {
        const int p = parent.at(i);
        if (p >= 0)
            symbols[p].children.append(symbols.at(i));
    }

    // children 是从后往前组装的（倒序），按起始行排回位置序（对位 VSCode 顶层符号位置序）。
    auto byStart = [](const DocumentSymbol &a, const DocumentSymbol &b) {
        return a.range.startLineNumber < b.range.startLineNumber;
    };
    for (DocumentSymbol &s : symbols)
        std::sort(s.children.begin(), s.children.end(), byStart);

    // roots = parent==-1，按起始行升序。
    QList<DocumentSymbol> roots;
    for (int i = 0; i < n; ++i)
        if (parent.at(i) < 0)
            roots.append(symbols.at(i));
    std::sort(roots.begin(), roots.end(), byStart);
    symbols = roots;
}

} // namespace

QList<DocumentSymbol> scanLineSymbols(const QByteArray &source, const QList<LineSymbolRule> &rules, int maxSymbols)
{
    QList<DocumentSymbol> symbols;
    if (source.isEmpty() || rules.isEmpty() || maxSymbols <= 0)
        return symbols;

    const QStringList lines = QString::fromUtf8(source).split(QLatin1Char('\n'));
    for (int index = 0; index < lines.size(); ++index)
    {
        if (symbols.size() >= maxSymbols)
            break;
        const QString &text = lines.at(index);
        // 控制流/返回语句不是符号声明：任何语言都以这些关键字开头，跳过整行，
        // 避免把 `return QString();`、`if (...)` 误扫成函数符号（正则 lookahead 在
        // 不同正则引擎下行为不一，代码层过滤更可靠）。
        const QString trimmed = text.trimmed();
        const QStringList kNonDeclPrefixes{
            QStringLiteral("return "),    QStringLiteral("if ("),     QStringLiteral("if("),
            QStringLiteral("for ("),      QStringLiteral("for("),     QStringLiteral("while ("),
            QStringLiteral("while("),     QStringLiteral("switch ("), QStringLiteral("switch("),
            QStringLiteral("case "),      QStringLiteral("else"),     QStringLiteral("do {"),
            QStringLiteral("try {"),      QStringLiteral("catch ("),  QStringLiteral("throw "),
            QStringLiteral("co_return "), QStringLiteral("break;"),   QStringLiteral("continue;")};
        bool nonDecl = false;
        for (const QString &p : kNonDeclPrefixes)
        {
            if (trimmed.startsWith(p))
            {
                nonDecl = true;
                break;
            }
        }
        if (nonDecl)
            continue;
        // 纯函数调用语句 `foo(args);` 不是声明：行内只有一个调用、无返回类型。
        // 用正则排除（覆盖 C/C++/JS/Python 等常见形态），避免误当成函数符号。
        static const QRegularExpression kBareCall(QStringLiteral(R"(^[A-Za-z_]\w*\s*\([^)]*\)\s*;?$)"));
        if (kBareCall.match(trimmed).hasMatch())
            continue;
        for (const LineSymbolRule &rule : rules)
        {
            const QRegularExpressionMatch match = rule.pattern.match(text);
            if (!match.hasMatch())
                continue;
            const QString name = match.captured(1);
            if (name.isEmpty())
                continue;

            DocumentSymbol symbol;
            symbol.name = name;
            symbol.detail = text.trimmed();
            symbol.kind = rule.kind;
            const int line = index + 1; // VSCode 行列 1 基
            symbol.range = {line, 1, line, static_cast<int>(text.size()) + 1};
            const int startColumn = static_cast<int>(match.capturedStart(1)) + 1;
            const int endColumn = static_cast<int>(match.capturedEnd(1)) + 1;
            symbol.selectionRange = {line, startColumn, line, endColumn};

            // 计算作用域末行：让 range 覆盖符号体，面包屑才能在符号声明行之外定位到它。
            switch (rule.scope)
            {
                case SymbolScopeStyle::Braces:
                    // 声明行未必带 '{'（C++ 常见签名行 + 下一行函数体），braceScopeEndLine
                    // 会从声明行往后找第一个配对块；找不到则保持单行（如纯声明 `;`）。
                    symbol.range.endLineNumber = braceScopeEndLine(lines, line);
                    break;
                case SymbolScopeStyle::Indentation:
                    symbol.range.endLineNumber = indentationScopeEndLine(lines, line);
                    break;
                case SymbolScopeStyle::None: break;
            }
            symbols.append(symbol);
            break; // 一行只取一个符号，避免同一声明被多条规则重复收录
        }
    }

    // 按起始行升序（原本就是扫描顺序），再按区间嵌套建立 children 层级。
    nestSymbols(symbols);
    return symbols;
}

} // namespace

// ==== 内置语言符号 provider（原 BuiltinDocumentSymbolProviders 并入本文件）====

namespace {

class CppDocumentSymbolProvider final : public DocumentSymbolProvider
{
public:
    QString displayName() const override { return QStringLiteral("C/C++"); }
    QStringList languageIds() const override
    {
        return {QStringLiteral("c"), QStringLiteral("cpp"), QStringLiteral("cuda-cpp"), QStringLiteral("objective-c"),
                QStringLiteral("objective-cpp")};
    }
    QList<DocumentSymbol> provideDocumentSymbols(const OutlineTarget &target) override
    {
        // 规则表调用期构造，避免静态初始化抛异常（clang-tidy bugprone-throwing-static-initialization）。
        return scanLineSymbols(
            target.source,
            {
                {QRegularExpression(QStringLiteral(R"(^\s*namespace\s+([A-Za-z_]\w*))")), SymbolKind::Namespace},
                {QRegularExpression(QStringLiteral(R"(^\s*enum(?:\s+class)?\s+([A-Za-z_]\w*))")), SymbolKind::Enum},
                {QRegularExpression(QStringLiteral(R"(^\s*(?:class|struct|union)\s+([A-Za-z_]\w*))")),
                 SymbolKind::Class},
                // 函数声明：C++ 常见风格是签名行 + 下一行 '{'，故不强制本行有 '{'；
                // 用负向断言排除 if/for/while 等控制流，用行尾可选 '{'/';' 收口整行。
                {QRegularExpression(QStringLiteral(
                     R"(^\s*(?!(?:if|for|while|switch|catch|return|sizeof|delete|new)\b)(?![A-Za-z_]\w*\s*\()[\w:<>,\s\*&]+?\s+([A-Za-z_]\w*)\s*\([^;{}]*\).*$)")),
                 SymbolKind::Function},
            });
    }
};

class PythonDocumentSymbolProvider final : public DocumentSymbolProvider
{
public:
    QString displayName() const override { return QStringLiteral("Python"); }
    QStringList languageIds() const override { return {QStringLiteral("python")}; }
    QList<DocumentSymbol> provideDocumentSymbols(const OutlineTarget &target) override
    {
        return scanLineSymbols(target.source,
                               {
                                   {QRegularExpression(QStringLiteral(R"(^\s*class\s+([A-Za-z_]\w*))")),
                                    SymbolKind::Class, SymbolScopeStyle::Indentation},
                                   {QRegularExpression(QStringLiteral(R"(^\s*(?:async\s+)?def\s+([A-Za-z_]\w*))")),
                                    SymbolKind::Function, SymbolScopeStyle::Indentation},
                               });
    }
};

class JavaScriptDocumentSymbolProvider final : public DocumentSymbolProvider
{
public:
    QString displayName() const override { return QStringLiteral("JavaScript/TypeScript"); }
    QStringList languageIds() const override
    {
        return {QStringLiteral("javascript"), QStringLiteral("typescript"), QStringLiteral("javascriptreact"),
                QStringLiteral("typescriptreact")};
    }
    QList<DocumentSymbol> provideDocumentSymbols(const OutlineTarget &target) override
    {
        return scanLineSymbols(
            target.source,
            {
                {QRegularExpression(QStringLiteral(R"(^\s*(?:export\s+)?(?:default\s+)?class\s+([A-Za-z_$][\w$]*))")),
                 SymbolKind::Class},
                {QRegularExpression(
                     QStringLiteral(R"(^\s*(?:export\s+)?(?:default\s+)?(?:async\s+)?function\s+([A-Za-z_$][\w$]*))")),
                 SymbolKind::Function},
            });
    }
};

// provider 实例为进程级只读对象：注册后永不变，故用函数内静态。
CppDocumentSymbolProvider &cppProvider()
{
    static CppDocumentSymbolProvider provider;
    return provider;
}

PythonDocumentSymbolProvider &pythonProvider()
{
    static PythonDocumentSymbolProvider provider;
    return provider;
}

JavaScriptDocumentSymbolProvider &javaScriptProvider()
{
    static JavaScriptDocumentSymbolProvider provider;
    return provider;
}

} // namespace

void registerBuiltinDocumentSymbolProviders()
{
    static std::once_flag once;
    std::call_once(once, []() {
        DocumentSymbolProviderRegistry &registry = DocumentSymbolProviderRegistry::instance();
        registry.registerProvider(&cppProvider());
        registry.registerProvider(&pythonProvider());
        registry.registerProvider(&javaScriptProvider());
    });
}

// ==== 注册表实现（原 documentSymbols.cpp 正文，重写文件时漏掉，此处补回）====
DocumentSymbolProviderRegistry &DocumentSymbolProviderRegistry::instance()
{
    static DocumentSymbolProviderRegistry registry;
    return registry;
}

void DocumentSymbolProviderRegistry::registerProvider(DocumentSymbolProvider *provider)
{
    if (provider == nullptr || m_providers.contains(provider))
        return;
    m_providers.append(provider);
}

void DocumentSymbolProviderRegistry::unregisterProvider(DocumentSymbolProvider *provider)
{
    m_providers.removeAll(provider);
}

QList<DocumentSymbolProvider *> DocumentSymbolProviderRegistry::ordered(const QString &languageId) const
{
    QList<DocumentSymbolProvider *> hits;
    for (DocumentSymbolProvider *provider : m_providers)
    {
        const QStringList ids = provider->languageIds();
        // 空 selector 对位基准的 '*'（不限语言）；否则精确匹配 languageId。
        if (ids.isEmpty() || ids.contains(languageId, Qt::CaseInsensitive))
            hits.append(provider);
    }
    return hits;
}
} // namespace nextpilot::plotscope::editor
