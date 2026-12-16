#pragma once

// 对位 VSCode `src/vs/base/common/search.ts`（VSCode 1.148.0，commit 661626d0）。
//
// 本文件全部搬完：`buildReplaceStringWithCasePreserved`（search.ts:8-32）、
// `validateSpecificSpecialCharacter`（search.ts:34-37）、
// `buildReplaceStringForSpecificSpecialCharacter`（search.ts:39-48）。
//
// 承载差异（如实标注）：基准 `matches: string[] | null` 用 `std::optional<QStringList>` 承载，
// `matches[0][0]` 这类下标取值改用 `QChar` 访问，空串判断与基准一致。

#include "base/common/strings.h"

#include <QChar>
#include <QString>
#include <QStringList>

#include <optional>

namespace nextpilot::plotscope::base {

namespace searchDetail {

// search.ts:34 `function validateSpecificSpecialCharacter(matches, pattern, specialCharacter): boolean`
inline bool validateSpecificSpecialCharacter(const QStringList &matches, const QString &pattern,
                                             const QString &specialCharacter)
{
    const bool doesContainSpecialCharacter =
        matches[0].indexOf(specialCharacter) != -1 && pattern.indexOf(specialCharacter) != -1;
    return doesContainSpecialCharacter &&
           matches[0].split(specialCharacter).size() == pattern.split(specialCharacter).size();
}

// search.ts:39 `function buildReplaceStringForSpecificSpecialCharacter(matches, pattern, specialCharacter): string`
inline QString buildReplaceStringForSpecificSpecialCharacter(const QStringList &matches, const QString &pattern,
                                                             const QString &specialCharacter);

} // namespace searchDetail

// search.ts:8 `export function buildReplaceStringWithCasePreserved(matches: string[] | null, pattern: string): string`
inline QString buildReplaceStringWithCasePreserved(const std::optional<QStringList> &matches, const QString &pattern)
{
    if (matches.has_value() && !matches->isEmpty() && !(*matches)[0].isEmpty())
    {
        const bool containsHyphens =
            searchDetail::validateSpecificSpecialCharacter(*matches, pattern, QStringLiteral("-"));
        const bool containsUnderscores =
            searchDetail::validateSpecificSpecialCharacter(*matches, pattern, QStringLiteral("_"));
        if (containsHyphens && !containsUnderscores)
        {
            return searchDetail::buildReplaceStringForSpecificSpecialCharacter(*matches, pattern, QStringLiteral("-"));
        }
        else if (!containsHyphens && containsUnderscores)
        {
            return searchDetail::buildReplaceStringForSpecificSpecialCharacter(*matches, pattern, QStringLiteral("_"));
        }
        if ((*matches)[0].toUpper() == (*matches)[0])
        {
            return pattern.toUpper();
        }
        else if ((*matches)[0].toLower() == (*matches)[0])
        {
            return pattern.toLower();
        }
        else if (foundation::strings::containsUppercaseCharacter(QString((*matches)[0][0])) && !pattern.isEmpty())
        {
            return QString(pattern[0].toUpper()) + pattern.mid(1);
        }
        else if (QString((*matches)[0][0].toUpper()) != QString((*matches)[0][0]) && !pattern.isEmpty())
        {
            return QString(pattern[0].toLower()) + pattern.mid(1);
        }
        else
        {
            // we don't understand its pattern yet.
            return pattern;
        }
    }
    else
    {
        return pattern;
    }
}

namespace searchDetail {

// search.ts:39
inline QString buildReplaceStringForSpecificSpecialCharacter(const QStringList &matches, const QString &pattern,
                                                             const QString &specialCharacter)
{
    const QStringList splitPatternAtSpecialCharacter = pattern.split(specialCharacter);
    const QStringList splitMatchAtSpecialCharacter = matches[0].split(specialCharacter);
    QString replaceString;

    for (int index = 0; index < splitPatternAtSpecialCharacter.size(); ++index)
    {
        replaceString += buildReplaceStringWithCasePreserved(QStringList{splitMatchAtSpecialCharacter.value(index)},
                                                             splitPatternAtSpecialCharacter[index]) +
                         specialCharacter;
    }

    return replaceString.left(replaceString.size() - 1);
}

} // namespace searchDetail

} // namespace nextpilot::plotscope::base
