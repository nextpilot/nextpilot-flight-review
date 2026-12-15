#include "editor/contrib/documentSymbols/browser/LineSymbolScanner.h"

#include <QString>
#include <QStringList>

#include <algorithm>

namespace nextpilot::plotscope::editor {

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

} // namespace nextpilot::plotscope::editor
