#pragma once

// 对位 VSCode `src/vs/base/common/jsonFormatter.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 搬入：`FormattingOptions`（:8）、`Edit`（:26）、`Range`（:44）、`format`（:56）、
// `toFormattedString`（:210）、`repeat`（:218）、`computeIndentLevel`（:226）、`getEOL`（:244）、
// `isEOL`（:259）。
//
// 承载差异（如实标注）：
//   - 基准 `range: Range | undefined` 落 `std::optional<Range>`（空 = undefined）。
//   - 基准 `FormattingOptions` 的可选字段落 `std::optional`；`options.tabSize || 4` 落
//     `tabSize.value_or(4)`，`options.insertSpaces` 的真值判断落 `value_or(false)`。
//   - 基准 `toFormattedString` 的 `JSON.stringify(obj, undefined, indent)` 落
//     `QJsonDocument::Indented`（固定 4 空格）后按 `insertSpaces`/`tabSize` 重排缩进。

#include "base/common/json.h"

#include <QChar>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QString>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace nextpilot::plotscope::base {

// jsonFormatter.ts:8 `export interface FormattingOptions`
struct FormattingOptions
{
    // If indentation is based on spaces (`insertSpaces` = true), then what is the number of spaces that make an indent?
    std::optional<int> tabSize;
    // Is indentation based on spaces?
    std::optional<bool> insertSpaces;
    // The default 'end of line' character. If not set, '\n' is used as default.
    std::optional<QString> eol;
};

// jsonFormatter.ts:26 `export interface Edit`
struct Edit
{
    // The start offset of the modification.
    int offset = 0;
    // The length of the modification. Must not be negative. Empty length represents an *insert*.
    int length = 0;
    // The new content. Empty content represents a *remove*.
    QString content;
};

// jsonFormatter.ts:44 `export interface Range`
struct Range
{
    // The start offset of the range.
    int offset = 0;
    // The length of the range. Must not be negative.
    int length = 0;
};

// jsonFormatter.ts:218 `function repeat(s: string, count: number): string`
inline QString repeat(const QString &s, int count)
{
    QString result;
    for (int i = 0; i < count; i++)
    {
        result += s;
    }
    return result;
}

// jsonFormatter.ts:259 `export function isEOL(text: string, offset: number)`
inline bool isEOL(const QString &text, int offset)
{
    const QString ch = offset >= 0 && offset < text.length() ? QString(text.at(offset)) : QString();
    return QStringLiteral("\r\n").indexOf(ch) != -1;
}

// jsonFormatter.ts:244 `export function getEOL(options: FormattingOptions, text: string): string`
inline QString getEOL(const FormattingOptions &options, const QString &text)
{
    for (int i = 0; i < text.length(); i++)
    {
        const QChar ch = text.at(i);
        if (ch == QLatin1Char('\r'))
        {
            if (i + 1 < text.length() && text.at(i + 1) == QLatin1Char('\n'))
            {
                return QStringLiteral("\r\n");
            }
            return QStringLiteral("\r");
        }
        else if (ch == QLatin1Char('\n'))
        {
            return QStringLiteral("\n");
        }
    }
    return options.eol.value_or(QStringLiteral("\n"));
}

// jsonFormatter.ts:226 `function computeIndentLevel(content: string, options: FormattingOptions): number`
inline int computeIndentLevel(const QString &content, const FormattingOptions &options)
{
    int i = 0;
    int nChars = 0;
    const int tabSize = options.tabSize.value_or(4);
    while (i < content.length())
    {
        const QChar ch = content.at(i);
        if (ch == QLatin1Char(' '))
        {
            nChars++;
        }
        else if (ch == QLatin1Char('\t'))
        {
            nChars += tabSize;
        }
        else
        {
            break;
        }
        i++;
    }
    return static_cast<int>(std::floor(static_cast<double>(nChars) / static_cast<double>(tabSize)));
}

// jsonFormatter.ts:56 `export function format(documentText: string, range: Range | undefined, options: FormattingOptions): Edit[]`
inline std::vector<Edit> format(const QString &documentText, const std::optional<Range> &range,
                                const FormattingOptions &options)
{
    int initialIndentLevel = 0;
    QString formatText;
    int formatTextStart = 0;
    int rangeStart = 0;
    int rangeEnd = 0;
    if (range)
    {
        rangeStart = range->offset;
        rangeEnd = rangeStart + range->length;

        formatTextStart = rangeStart;
        while (formatTextStart > 0 && !isEOL(documentText, formatTextStart - 1))
        {
            formatTextStart--;
        }
        int endOffset = rangeEnd;
        while (endOffset < documentText.length() && !isEOL(documentText, endOffset))
        {
            endOffset++;
        }
        formatText = documentText.mid(formatTextStart, endOffset - formatTextStart);
        initialIndentLevel = computeIndentLevel(formatText, options);
    }
    else
    {
        formatText = documentText;
        initialIndentLevel = 0;
        formatTextStart = 0;
        rangeStart = 0;
        rangeEnd = documentText.length();
    }
    const QString eol = getEOL(options, documentText);

    bool lineBreak = false;
    int indentLevel = 0;
    QString indentValue;
    if (options.insertSpaces.value_or(false))
    {
        indentValue = repeat(QStringLiteral(" "), options.tabSize.value_or(4));
    }
    else
    {
        indentValue = QStringLiteral("\t");
    }

    const auto scanner = createScanner(formatText, false);
    bool hasError = false;

    auto newLineAndIndent = [&]() -> QString { return eol + repeat(indentValue, initialIndentLevel + indentLevel); };
    auto scanNext = [&]() -> SyntaxKind {
        SyntaxKind token = scanner->scan();
        lineBreak = false;
        while (token == SyntaxKind::Trivia || token == SyntaxKind::LineBreakTrivia)
        {
            lineBreak = lineBreak || (token == SyntaxKind::LineBreakTrivia);
            token = scanner->scan();
        }
        hasError = token == SyntaxKind::Unknown || scanner->getTokenError() != ScanError::None;
        return token;
    };
    std::vector<Edit> editOperations;
    auto addEdit = [&](const QString &text, int startOffset, int endOffset) {
        if (!hasError && startOffset < rangeEnd && endOffset > rangeStart &&
            documentText.mid(startOffset, endOffset - startOffset) != text)
        {
            editOperations.push_back(Edit{startOffset, endOffset - startOffset, text});
        }
    };

    SyntaxKind firstToken = scanNext();

    if (firstToken != SyntaxKind::EOF)
    {
        const int firstTokenStart = scanner->getTokenOffset() + formatTextStart;
        const QString initialIndent = repeat(indentValue, initialIndentLevel);
        addEdit(initialIndent, formatTextStart, firstTokenStart);
    }

    while (firstToken != SyntaxKind::EOF)
    {
        int firstTokenEnd = scanner->getTokenOffset() + scanner->getTokenLength() + formatTextStart;
        SyntaxKind secondToken = scanNext();

        QString replaceContent;
        while (!lineBreak &&
               (secondToken == SyntaxKind::LineCommentTrivia || secondToken == SyntaxKind::BlockCommentTrivia))
        {
            // comments on the same line: keep them on the same line, but ignore them otherwise
            const int commentTokenStart = scanner->getTokenOffset() + formatTextStart;
            addEdit(QStringLiteral(" "), firstTokenEnd, commentTokenStart);
            firstTokenEnd = scanner->getTokenOffset() + scanner->getTokenLength() + formatTextStart;
            replaceContent = secondToken == SyntaxKind::LineCommentTrivia ? newLineAndIndent() : QStringLiteral("");
            secondToken = scanNext();
        }

        if (secondToken == SyntaxKind::CloseBraceToken)
        {
            if (firstToken != SyntaxKind::OpenBraceToken)
            {
                indentLevel--;
                replaceContent = newLineAndIndent();
            }
        }
        else if (secondToken == SyntaxKind::CloseBracketToken)
        {
            if (firstToken != SyntaxKind::OpenBracketToken)
            {
                indentLevel--;
                replaceContent = newLineAndIndent();
            }
        }
        else
        {
            switch (firstToken)
            {
                case SyntaxKind::OpenBracketToken:
                case SyntaxKind::OpenBraceToken:
                    indentLevel++;
                    replaceContent = newLineAndIndent();
                    break;
                case SyntaxKind::CommaToken:
                case SyntaxKind::LineCommentTrivia: replaceContent = newLineAndIndent(); break;
                case SyntaxKind::BlockCommentTrivia:
                    if (lineBreak)
                    {
                        replaceContent = newLineAndIndent();
                    }
                    else
                    {
                        // symbol following comment on the same line: keep on same line, separate with ' '
                        replaceContent = QStringLiteral(" ");
                    }
                    break;
                case SyntaxKind::ColonToken: replaceContent = QStringLiteral(" "); break;
                case SyntaxKind::StringLiteral:
                    if (secondToken == SyntaxKind::ColonToken)
                    {
                        replaceContent = QStringLiteral("");
                        break;
                    }
                    [[fallthrough]];
                case SyntaxKind::NullKeyword:
                case SyntaxKind::TrueKeyword:
                case SyntaxKind::FalseKeyword:
                case SyntaxKind::NumericLiteral:
                case SyntaxKind::CloseBraceToken:
                case SyntaxKind::CloseBracketToken:
                    if (secondToken == SyntaxKind::LineCommentTrivia || secondToken == SyntaxKind::BlockCommentTrivia)
                    {
                        replaceContent = QStringLiteral(" ");
                    }
                    else if (secondToken != SyntaxKind::CommaToken && secondToken != SyntaxKind::EOF)
                    {
                        hasError = true;
                    }
                    break;
                case SyntaxKind::Unknown: hasError = true; break;
                default: break;
            }
            if (lineBreak &&
                (secondToken == SyntaxKind::LineCommentTrivia || secondToken == SyntaxKind::BlockCommentTrivia))
            {
                replaceContent = newLineAndIndent();
            }
        }
        const int secondTokenStart = scanner->getTokenOffset() + formatTextStart;
        addEdit(replaceContent, firstTokenEnd, secondTokenStart);
        firstToken = secondToken;
    }
    return editOperations;
}

/**
 * Creates a formatted string out of the object passed as argument, using the given formatting options
 * @param any The object to stringify and format
 * @param options The formatting options to use
 */
// jsonFormatter.ts:210 `export function toFormattedString(obj: unknown, options: FormattingOptions)`
inline QString toFormattedString(const QVariant &obj, const FormattingOptions &options)
{
    // 基准 `JSON.stringify(obj, undefined, insertSpaces ? tabSize || 4 : '\t')`：
    // 这里取 QJsonDocument 的缩进输出后按目标缩进重排（承载差异见文件头）。
    const QJsonDocument document = QJsonDocument::fromVariant(obj);
    const QString content = QString::fromUtf8(document.toJson(QJsonDocument::Indented));

    const QString indentUnit = options.insertSpaces.value_or(false)
                                   ? repeat(QStringLiteral(" "), options.tabSize.value_or(4))
                                   : QStringLiteral("\t");

    QString formatted;
    int index = 0;
    while (index < content.length())
    {
        int lineEnd = content.indexOf(QLatin1Char('\n'), index);
        if (lineEnd < 0)
        {
            lineEnd = content.length();
        }
        const QString line = content.mid(index, lineEnd - index);
        int leading = 0;
        while (leading + 4 <= line.length() && line.mid(leading, 4) == QStringLiteral("    "))
        {
            leading += 4;
        }
        formatted += repeat(indentUnit, leading / 4) + line.mid(leading);
        if (lineEnd < content.length())
        {
            formatted += QLatin1Char('\n');
        }
        index = lineEnd + 1;
    }

    if (options.eol.has_value())
    {
        formatted.replace(QRegularExpression(QStringLiteral("\r\n|\r|\n")), *options.eol);
    }
    return formatted;
}

} // namespace nextpilot::plotscope::base
