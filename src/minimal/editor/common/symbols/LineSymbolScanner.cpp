#include "editor/common/symbols/LineSymbolScanner.h"

#include <QString>
#include <QStringList>

namespace nextpilot::plotscope::editor {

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
            symbols.append(symbol);
            break; // 一行只取一个符号，避免同一声明被多条规则重复收录
        }
    }
    return symbols;
}

} // namespace nextpilot::plotscope::editor
