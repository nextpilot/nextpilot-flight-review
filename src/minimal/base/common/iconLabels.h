#pragma once

// 对位 VSCode `src/vs/base/common/iconLabels.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 承载 `escapeIcons`（iconLabels.ts:12）、`markdownEscapeEscapedIcons`（:18）、`stripIcons`（:26）、
// `getCodiconAriaLabel`（:35）、`IParsedLabelWithIcons`（:43）、`parseLabelWithIcons`（:50）、
// `matchesFuzzyIconAware`（:80），以及文件级的 `iconStartMarker` / `iconsRegex` /
// `escapeIconsRegex` / `markdownEscapedIconsRegex` / `stripIconsRegex` / `_parseIconsRegex`。
//
// 语言映射：
//   - 文件级 `const ... = new RegExp(...)` 落成匿名命名空间里的 `QRegularExpression` 常量，命名与基准一致。
//   - 基准 `parseLabelWithIcons` 依赖正则的 `lastIndex` 递增扫描，C++ 用 `globalMatch` 迭代等价实现：
//     每段普通文本按字符数逐位填 `iconOffsets`，图标段整段加 `iconsOffset`。
//   - `IParsedLabelWithIcons.iconOffsets?: readonly number[]` 用 `std::optional<std::vector<int>>` 承载。
//   - `matchesFuzzyIconAware` 的 `IMatch[] | null` 用 `std::optional<std::vector<IMatch>>` 承载。

#include "base/common/filters.h"
#include "base/common/strings.h"
#include "base/common/themables.h"

#include <QRegularExpression>
#include <QString>

#include <optional>
#include <vector>

namespace nextpilot::plotscope::base {

// 基准 filters.ts / strings.ts 在本仓分属 foundation 下的 filters / strings 命名空间，
// 同一模块内直接按基准名引用，故在此引入名字。
using foundation::filters::emptyMatches;
using foundation::filters::IMatch;
using foundation::filters::matchesFuzzy;
using foundation::strings::ltrim;

namespace {

inline const QString iconStartMarker = QStringLiteral("$(");

inline const QRegularExpression iconsRegex(
    QStringLiteral("\\$\\(%1(?:%2)?\\)").arg(ThemeIcon::iconNameExpression, ThemeIcon::iconModifierExpression),
    QRegularExpression::UseUnicodePropertiesOption);

inline const QRegularExpression escapeIconsRegex(QStringLiteral("(\\\\)?%1").arg(iconsRegex.pattern()),
                                                 QRegularExpression::UseUnicodePropertiesOption);

inline const QRegularExpression markdownEscapedIconsRegex(QStringLiteral("\\\\%1").arg(iconsRegex.pattern()),
                                                          QRegularExpression::UseUnicodePropertiesOption);

inline const QRegularExpression stripIconsRegex(QStringLiteral("(\\s)?(\\\\)?%1(\\s)?").arg(iconsRegex.pattern()),
                                                QRegularExpression::UseUnicodePropertiesOption);

inline const QRegularExpression _parseIconsRegex(QStringLiteral("\\$\\(%1+\\)").arg(ThemeIcon::iconNameCharacter),
                                                 QRegularExpression::UseUnicodePropertiesOption);

} // namespace

inline QString escapeIcons(const QString &text)
{
    QString result;
    int last = 0;
    QRegularExpressionMatchIterator iterator = escapeIconsRegex.globalMatch(text);
    while (iterator.hasNext())
    {
        const QRegularExpressionMatch match = iterator.next();
        result += text.mid(last, match.capturedStart() - last);
        const QString escaped = match.captured(1);
        result += escaped.isEmpty() ? QStringLiteral("\\") + match.captured(0) : match.captured(0);
        last = match.capturedEnd();
    }
    result += text.mid(last);
    return result;
}

inline QString markdownEscapeEscapedIcons(const QString &text)
{
    // Need to add an extra \ for escaping in markdown
    QString result;
    int last = 0;
    QRegularExpressionMatchIterator iterator = markdownEscapedIconsRegex.globalMatch(text);
    while (iterator.hasNext())
    {
        const QRegularExpressionMatch match = iterator.next();
        result += text.mid(last, match.capturedStart() - last);
        result += QStringLiteral("\\") + match.captured(0);
        last = match.capturedEnd();
    }
    result += text.mid(last);
    return result;
}

/**
 * Takes a label with icons (`$(iconId)xyz`)  and strips the icons out (`xyz`)
 */
inline QString stripIcons(const QString &text)
{
    if (text.indexOf(iconStartMarker) == -1)
    {
        return text;
    }

    QString result;
    int last = 0;
    QRegularExpressionMatchIterator iterator = stripIconsRegex.globalMatch(text);
    while (iterator.hasNext())
    {
        const QRegularExpressionMatch match = iterator.next();
        result += text.mid(last, match.capturedStart() - last);
        const QString preWhitespace = match.captured(1);
        const QString escaped = match.captured(2);
        const QString postWhitespace = match.captured(3);
        result += escaped.isEmpty() ? (!preWhitespace.isEmpty() ? preWhitespace : postWhitespace) : match.captured(0);
        last = match.capturedEnd();
    }
    result += text.mid(last);
    return result;
}

/**
 * Takes a label with icons (`$(iconId)xyz`), removes the icon syntax adds whitespace so that screen readers can read
 * the text better.
 */
inline QString getCodiconAriaLabel(const QString &text)
{
    if (text.isEmpty())
    {
        return QString();
    }

    static const QRegularExpression codiconNameRegex(QStringLiteral("\\$\\((.*?)\\)"));
    QString result;
    int last = 0;
    QRegularExpressionMatchIterator iterator = codiconNameRegex.globalMatch(text);
    while (iterator.hasNext())
    {
        const QRegularExpressionMatch match = iterator.next();
        result += text.mid(last, match.capturedStart() - last);
        result += QStringLiteral(" ") + match.captured(1) + QStringLiteral(" ");
        last = match.capturedEnd();
    }
    result += text.mid(last);
    return result.trimmed();
}

struct IParsedLabelWithIcons
{
    const QString text;
    const std::optional<std::vector<int>> iconOffsets;
};

/**
 * Takes a label with icons (`abc $(iconId)xyz`) and returns the text (`abc xyz`) and the offsets of the icons (`[3]`)
 */
inline IParsedLabelWithIcons parseLabelWithIcons(const QString &input)
{
    QString text;
    std::vector<int> iconOffsets;
    int iconsOffset = 0;

    int pos = 0;
    QRegularExpressionMatchIterator iterator = _parseIconsRegex.globalMatch(input);
    while (iterator.hasNext())
    {
        const QRegularExpressionMatch match = iterator.next();

        const QString chars = input.mid(pos, match.capturedStart() - pos);
        if (chars.length() > 0)
        {
            text += chars;
            for (int i = 0; i < chars.length(); i++)
            {
                iconOffsets.push_back(iconsOffset);
            }
        }

        iconsOffset += match.capturedLength();
        pos = match.capturedEnd();
    }

    const QString tail = input.mid(pos);
    if (tail.length() > 0)
    {
        text += tail;
        for (int i = 0; i < tail.length(); i++)
        {
            iconOffsets.push_back(iconsOffset);
        }
    }

    return IParsedLabelWithIcons{text, iconOffsets};
}

inline std::optional<std::vector<IMatch>> matchesFuzzyIconAware(const QString &query,
                                                                const IParsedLabelWithIcons &target,
                                                                bool enableSeparateSubstringMatching = false)
{
    const QString &text = target.text;
    const std::optional<std::vector<int>> &iconOffsets = target.iconOffsets;

    // Return early if there are no icon markers in the word to match against
    if (!iconOffsets.has_value() || iconOffsets->empty())
    {
        return matchesFuzzy(query, text, enableSeparateSubstringMatching);
    }

    // Trim the word to match against because it could have leading
    // whitespace now if the word started with an icon
    const QString wordToMatchAgainstWithoutIconsTrimmed = ltrim(text, QStringLiteral(" "));
    const int leadingWhitespaceOffset = text.length() - wordToMatchAgainstWithoutIconsTrimmed.length();

    // match on value without icon
    std::optional<std::vector<IMatch>> matches =
        matchesFuzzy(query, wordToMatchAgainstWithoutIconsTrimmed, enableSeparateSubstringMatching);

    // 基准 `matches === emptyMatches` 是同一对象引用比较；C++ 用空匹配的内容判定承载。
    if (matches.has_value() && matches->size() == 1 && (*matches)[0].start == 0 && (*matches)[0].end == 0)
    {
        return matches;
    }

    // Map matches back to offsets with icon and trimming
    if (matches.has_value())
    {
        for (IMatch &match : *matches)
        {
            const int iconOffset = (*iconOffsets)[static_cast<size_t>(match.start + leadingWhitespaceOffset)] /* icon
             offsets at index */
                                   + leadingWhitespaceOffset /* overall leading whitespace offset */;
            match.start += iconOffset;
            match.end += iconOffset;
        }
    }

    return matches;
}

} // namespace nextpilot::plotscope::base
