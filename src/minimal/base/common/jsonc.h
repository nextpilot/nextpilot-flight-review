#pragma once

// 对位 VSCode `src/vs/base/common/jsonc.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`stripComments`（jsonc.ts:22-46）、`parse`（jsonc.ts:55-64）。
//
// 承载差异（如实标注）：
//   - 基准 `parse<T>(content): T` 用泛型由调用方指定目标类型，C++ 无同形态承载，改为返回
//     `QJsonDocument`（由调用方自取 object/array），解析失败抛 `std::runtime_error` 承载基准
//     `JSON.parse` 的 SyntaxError。
//   - 基准 `String.replace(regexp, fn)` 的回调替换在 Qt 无对应入口，改为按 `globalMatch`
//     逐段拼接：命中之间原样拷贝，命中段按五个分支各自改写，等价基准的替换函数。

#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QString>

#include <stdexcept>

namespace nextpilot::plotscope::base {

namespace jsoncDetail {

// jsonc.ts:11 `const regexp = /("[^"\\]*(?:\\.[^"\\]*)*")|('[^'\\]*(?:\\.[^'\\]*)*')|(\/\*...)|(\/{2,}...)|(,\s*[}\]])/g`
inline const QRegularExpression &commentRegexp()
{
    static const QRegularExpression regexp(QStringLiteral(
        R"(("[^"\\]*(?:\\.[^"\\]*)*")|('[^'\\]*(?:\\.[^'\\]*)*')|(/\*[^/*]*(?:(?:\*|/)[^/*]*)*?\*/)|(/{2,}.*?(?:(?:\r?\n)|$))|(,\s*[}\]]))"));
    return regexp;
}

} // namespace jsoncDetail

// jsonc.ts:22 `export function stripComments(content: string): string`
// Strips single and multi line JavaScript comments from JSON content.
inline QString stripComments(const QString &content)
{
    QString result;
    int index = 0;

    QRegularExpressionMatchIterator it = jsoncDetail::commentRegexp().globalMatch(content);
    while (it.hasNext())
    {
        const QRegularExpressionMatch match = it.next();
        const int matchIndex = match.capturedStart(0);

        result += content.mid(index, matchIndex - index);

        // Only one of m1..m5 matches
        const QString m3 = match.captured(3);
        const QString m4 = match.captured(4);
        const QString m5 = match.captured(5);
        const QString whole = match.captured(0);

        if (!m3.isEmpty())
        {
            // A block comment. Replace with nothing
        }
        else if (!m4.isEmpty())
        {
            // Since m4 is a single line comment it is at least of length 2 (e.g. //)
            // If it ends in \r?\n then keep it.
            const int length = m4.size();
            if (m4[length - 1] == QLatin1Char('\n'))
            {
                result += m4[length - 2] == QLatin1Char('\r') ? QStringLiteral("\r\n") : QStringLiteral("\n");
            }
        }
        else if (!m5.isEmpty())
        {
            // Remove the trailing comma
            result += whole.mid(1);
        }
        else
        {
            // We match a string
            result += whole;
        }

        index = matchIndex + match.capturedLength(0);
    }

    result += content.mid(index);
    return result;
}

// jsonc.ts:55 `export function parse<T>(content: string): T`
// A drop-in replacement for JSON.parse that can parse JSON with comments and trailing commas.
inline QJsonDocument parse(const QString &content)
{
    const QString commentsStripped = stripComments(content);

    QJsonParseError parseError{};
    QJsonDocument document = QJsonDocument::fromJson(commentsStripped.toUtf8(), &parseError);
    if (parseError.error == QJsonParseError::NoError)
    {
        return document;
    }

    static const QRegularExpression trailingCommas(QStringLiteral(R"(,\s*([}\]))"));
    QString trailingCommasStripped = commentsStripped;
    trailingCommasStripped.replace(trailingCommas, QStringLiteral("\\1"));

    document = QJsonDocument::fromJson(trailingCommasStripped.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError)
    {
        throw std::runtime_error(parseError.errorString().toStdString());
    }
    return document;
}

} // namespace nextpilot::plotscope::base
