#pragma once

// 对位 VSCode `src/vs/base/common/envfile.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`parseEnvFile`（envfile.ts:14-100，含嵌套的 `parseLine` 与 `findIndexOutsideQuotes`）。
//
// 承载差异（如实标注）：基准返回 `Map<string, string>`，C++ 用 `std::map<QString, QString>` 承载；
// 基准内部函数是闭包，C++ 侧放在 `envfileDetail` 命名空间，签名与语义不变。

#include <QChar>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace nextpilot::plotscope::base {

namespace envfileDetail {

// envfile.ts:79 `function findIndexOutsideQuotes(text, predicate): number`
inline int findIndexOutsideQuotes(const QString &text, const std::function<bool(QChar)> &predicate)
{
    bool inQuote = false;
    QChar quoteChar;

    for (int i = 0; i < text.size(); ++i)
    {
        const QChar character = text[i];

        if (inQuote)
        {
            if (character == quoteChar && (i == 0 || text[i - 1] != QLatin1Char('\\')))
            {
                inQuote = false;
            }
        }
        else if (character == QLatin1Char('"') || character == QLatin1Char('\'') || character == QLatin1Char('`'))
        {
            inQuote = true;
            quoteChar = character;
        }
        else if (predicate(character))
        {
            return i;
        }
    }

    return -1;
}

// envfile.ts:37 `function parseLine(line): [string, string] | [null, null]`
inline std::optional<std::pair<QString, QString>> parseLine(QString line)
{
    // Handle export prefix
    if (line.startsWith(QStringLiteral("export ")))
    {
        line = line.mid(7).trimmed();
    }

    // Find the key-value separator
    const int separatorIndex =
        findIndexOutsideQuotes(line, [](QChar c) { return c == QLatin1Char('=') || c == QLatin1Char(':'); });
    if (separatorIndex == -1)
    {
        return std::nullopt;
    }

    const QString key = line.left(separatorIndex).trimmed();
    QString value = line.mid(separatorIndex + 1).trimmed();

    // Handle comments and remove them
    const int commentIndex = findIndexOutsideQuotes(value, [](QChar c) { return c == QLatin1Char('#'); });
    if (commentIndex != -1)
    {
        value = value.left(commentIndex).trimmed();
    }

    // Process quoted values
    if (value.size() >= 2)
    {
        const QChar firstChar = value[0];
        const QChar lastChar = value[value.size() - 1];

        if ((firstChar == QLatin1Char('"') && lastChar == QLatin1Char('"')) ||
            (firstChar == QLatin1Char('\'') && lastChar == QLatin1Char('\'')) ||
            (firstChar == QLatin1Char('`') && lastChar == QLatin1Char('`')))
        {
            // Remove surrounding quotes
            value = value.mid(1, value.size() - 2);

            // Handle escaped characters in double quotes
            if (firstChar == QLatin1Char('"'))
            {
                value.replace(QStringLiteral("\\n"), QStringLiteral("\n"));
                value.replace(QStringLiteral("\\r"), QStringLiteral("\r"));
            }
        }
    }

    return std::make_pair(key, value);
}

} // namespace envfileDetail

// envfile.ts:14 `export function parseEnvFile(src: string)`
// Parses a standard .env/.envrc file into a map of the environment variables it defines.
inline std::map<QString, QString> parseEnvFile(const QString &src)
{
    std::map<QString, QString> result;

    // Normalize line breaks
    QString normalizedSrc = src;
    normalizedSrc.replace(QRegularExpression(QStringLiteral("\r\n?")), QStringLiteral("\n"));
    const QStringList lines = normalizedSrc.split(QLatin1Char('\n'));

    for (const QString &rawLine : lines)
    {
        // Skip empty lines and comments
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
        {
            continue;
        }

        // Parse the line into key and value
        const auto parsed = envfileDetail::parseLine(line);
        if (parsed.has_value() && !parsed->first.isEmpty())
        {
            result[parsed->first] = parsed->second;
        }
    }

    return result;
}

} // namespace nextpilot::plotscope::base
