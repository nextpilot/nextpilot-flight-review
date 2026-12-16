// 对位基准 1.148.0 src/vs/base/common/comparers.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/filters.h"
#include "base/common/path.h"
#include "base/common/platform.h"

#include <QCollator>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <utility>

namespace nextpilot::plotscope::foundation {
namespace comparers {

// 对位 comparers.ts:15 intlFileNameCollatorBaseNumeric：numeric 排序、忽略大小写的文件名排序器。
// 基准用 Intl.Collator(numeric, sensitivity: 'base')；C++ 由 QCollator 承载（numeric + 忽略大小写），
// 不忽略重音——Qt 排序器无 base 灵敏度档，这是承载手段差异，不宣称等价。
inline const QCollator &intlFileNameCollatorBaseNumeric()
{
    static const QCollator collator = [] {
        QCollator c;
        c.setNumericMode(true);
        c.setCaseSensitivity(Qt::CaseInsensitive);
        return c;
    }();
    return collator;
}

// 对位 comparers.ts:40 compareFileNames(one, other, caseSensitive)。
// 基准实现只用忽略大小写的 base 排序器，caseSensitive 参数在函数体内未参与判定，据实保留签名。
inline int compareFileNames(const QString &one, const QString &other, bool caseSensitive = false)
{
    Q_UNUSED(caseSensitive);
    const int result = intlFileNameCollatorBaseNumeric().compare(one, other);

    // numeric 排序会让 compare(`foo1`, `foo01`) === 0，需消歧。
    if (result == 0 && one != other)
        return one < other ? -1 : 1;

    return result < 0 ? -1 : (result > 0 ? 1 : 0);
}

// 对位 comparers.ts:265 comparePathComponents(one, other, caseSensitive)。
inline int comparePathComponents(const QString &one, const QString &other, bool caseSensitive = false)
{
    const QString a = caseSensitive ? one : one.toLower();
    const QString b = caseSensitive ? other : other.toLower();

    if (a == b)
        return 0;

    return a < b ? -1 : 1;
}

// 对位 comparers.ts:278 comparePaths(one, other, caseSensitive)。
inline int comparePaths(const QString &one, const QString &other, bool caseSensitive = false)
{
    const QStringList oneParts = one.split(path::sep);
    const QStringList otherParts = other.split(path::sep);

    const int lastOne = oneParts.size() - 1;
    const int lastOther = otherParts.size() - 1;

    for (int i = 0;; i++)
    {
        const bool endOne = lastOne == i;
        const bool endOther = lastOther == i;

        if (endOne && endOther)
            return compareFileNames(oneParts.at(i), otherParts.at(i), caseSensitive);
        else if (endOne)
            return -1;
        else if (endOther)
            return 1;

        const int result = comparePathComponents(oneParts.at(i), otherParts.at(i), caseSensitive);

        if (result != 0)
            return result;
    }
}

// 对位 comparers.ts:333 compareByPrefix(one, other, lookFor)。
inline int compareByPrefix(const QString &one, const QString &other, const QString &lookFor)
{
    const QString elementAName = one.toLower();
    const QString elementBName = other.toLower();

    // 前缀命中的排在前面
    const bool elementAPrefixMatch = elementAName.startsWith(lookFor);
    const bool elementBPrefixMatch = elementBName.startsWith(lookFor);
    if (elementAPrefixMatch != elementBPrefixMatch)
        return elementAPrefixMatch ? -1 : 1;

    // 同前缀：更短的排前面，命中的更精确
    else if (elementAPrefixMatch && elementBPrefixMatch)
    {
        if (elementAName.size() < elementBName.size())
            return -1;

        if (elementAName.size() > elementBName.size())
            return 1;
    }

    return 0;
}

// 对位 comparers.ts:306 compareAnything(one, other, lookFor)。
inline int compareAnything(const QString &one, const QString &other, const QString &lookFor)
{
    const QString elementAName = one.toLower();
    const QString elementBName = other.toLower();

    // 前缀命中的排在前
    const int prefixCompare = compareByPrefix(one, other, lookFor);
    if (prefixCompare)
        return prefixCompare;

    // 后缀命中的排在前
    const bool elementASuffixMatch = elementAName.endsWith(lookFor);
    const bool elementBSuffixMatch = elementBName.endsWith(lookFor);
    if (elementASuffixMatch != elementBSuffixMatch)
        return elementASuffixMatch ? -1 : 1;

    // 按文件名理解
    const int r = compareFileNames(elementAName, elementBName);
    if (r != 0)
        return r;

    // 按名称比较
    const int localeResult = elementAName.localeAwareCompare(elementBName);
    return localeResult < 0 ? -1 : (localeResult > 0 ? 1 : 0);
}

// 对位 comparers.ts:177 FileNameMatch：`^(.*?)(\.([^.]*))?$`。
inline const QRegularExpression &FileNameMatch()
{
    static const QRegularExpression re(QStringLiteral("^(.*?)(\\.([^.]*))?$"));
    return re;
}

// 对位 comparers.ts:180 extractNameAndExtension(str, dotfilesAsNames)。
inline std::pair<QString, QString> extractNameAndExtension(const QString &str, bool dotfilesAsNames = false)
{
    const QRegularExpressionMatch match = str.isEmpty() ? QRegularExpressionMatch() : FileNameMatch().match(str);

    std::pair<QString, QString> result{match.hasMatch() ? match.captured(1) : QString(),
                                       match.hasMatch() ? match.captured(3) : QString()};

    // dotfilesAsNames：把只有扩展名的文件、以及以点开头的文件当作点文件名
    if (dotfilesAsNames && ((result.first.isEmpty() && !result.second.isEmpty()) ||
                            (!result.first.isEmpty() && result.first.at(0) == QLatin1Char('.'))))
    {
        result = {result.first + QLatin1Char('.') + result.second, QString()};
    }

    return result;
}

// 对位 comparers.ts:195 extractExtension(str)：点文件按名称处理，不取扩展名。
inline QString extractExtension(const QString &str)
{
    const QRegularExpressionMatch match = str.isEmpty() ? QRegularExpressionMatch() : FileNameMatch().match(str);
    if (!match.hasMatch())
        return {};

    const QString name = match.captured(1);
    const QString extension = match.captured(3);
    return (!name.isEmpty() && name.at(0) != QLatin1Char('.') && !extension.isEmpty()) ? extension : QString();
}

// 对位 comparers.ts:201 compareAndDisambiguateByLength(collator, one, other)。
inline int compareAndDisambiguateByLength(const QCollator &collator, const QString &one, const QString &other)
{
    const int result = collator.compare(one, other);
    if (result != 0)
        return result;

    // numeric 比较下 `foo1` 与 `foo01` 等价，按更短的排前来消歧
    if (one.size() != other.size())
        return one.size() < other.size() ? -1 : 1;

    return 0;
}

// 对位 comparers.ts:218 startsWithLower：首字符是小写字母。
inline bool startsWithLower(const QString &string)
{
    if (string.isEmpty())
        return false;
    const QString character = QString(string.at(0));
    return character.toUpper() != character;
}

// 对位 comparers.ts:225 startsWithUpper：首字符是大写字母。
inline bool startsWithUpper(const QString &string)
{
    if (string.isEmpty())
        return false;
    const QString character = QString(string.at(0));
    return character.toLower() != character;
}

// 对位 comparers.ts:241 compareCaseLowerFirst。
inline int compareCaseLowerFirst(const QString &one, const QString &other)
{
    if (startsWithLower(one) && startsWithUpper(other))
        return -1;
    return (startsWithUpper(one) && startsWithLower(other)) ? 1 : 0;
}

// 对位 comparers.ts:258 compareCaseUpperFirst。
inline int compareCaseUpperFirst(const QString &one, const QString &other)
{
    if (startsWithUpper(one) && startsWithLower(other))
        return -1;
    return (startsWithLower(one) && startsWithUpper(other)) ? 1 : 0;
}

// 对位 comparers.ts:24 intlFileNameCollatorNumeric：numeric 排序、区分大小写。
inline const QCollator &intlFileNameCollatorNumeric()
{
    static const QCollator collator = [] {
        QCollator c;
        c.setNumericMode(true);
        return c;
    }();
    return collator;
}

// 对位 comparers.ts:32 intlFileNameCollatorNumericCaseInsensitive：numeric 排序、忽略大小写、区分重音。
inline const QCollator &intlFileNameCollatorNumericCaseInsensitive()
{
    static const QCollator collator = [] {
        QCollator c;
        c.setNumericMode(true);
        c.setCaseSensitivity(Qt::CaseInsensitive);
        return c;
    }();
    return collator;
}

// 对位 comparers.ts:54 compareFileNamesDefault：按 numeric 排序器比较完整文件名。
inline int compareFileNamesDefault(const QString &one, const QString &other)
{
    return compareAndDisambiguateByLength(intlFileNameCollatorNumeric(), one, other);
}

// 对位 comparers.ts:63 compareFileNamesUpper：大写名排前，再按 numeric 排序器。
inline int compareFileNamesUpper(const QString &one, const QString &other)
{
    const int caseResult = compareCaseUpperFirst(one, other);
    if (caseResult != 0)
        return caseResult;
    return compareAndDisambiguateByLength(intlFileNameCollatorNumeric(), one, other);
}

// 对位 comparers.ts:72 compareFileNamesLower：小写名排前，再按 numeric 排序器。
inline int compareFileNamesLower(const QString &one, const QString &other)
{
    const int caseResult = compareCaseLowerFirst(one, other);
    if (caseResult != 0)
        return caseResult;
    return compareAndDisambiguateByLength(intlFileNameCollatorNumeric(), one, other);
}

// 对位 comparers.ts:81 compareFileNamesUnicode：按 unicode 值比较。
inline int compareFileNamesUnicode(const QString &one, const QString &other)
{
    if (one == other)
        return 0;
    return one < other ? -1 : 1;
}

// 对位 comparers.ts:93 compareFileExtensions：先扩展名、再文件名。
inline int compareFileExtensions(const QString &one, const QString &other)
{
    const auto [oneName, oneExtension] = extractNameAndExtension(one);
    const auto [otherName, otherExtension] = extractNameAndExtension(other);

    const QCollator &collator = intlFileNameCollatorBaseNumeric();
    int result = collator.compare(oneExtension, otherExtension);

    if (result == 0)
    {
        // numeric 比较下 `foo1` 与 `foo01` 等价，按 unicode 消歧
        if (oneExtension != otherExtension)
            return oneExtension < otherExtension ? -1 : 1;

        // 扩展名相同，比较文件名
        result = collator.compare(oneName, otherName);

        if (result == 0 && oneName != otherName)
            return oneName < otherName ? -1 : 1;
    }

    return result < 0 ? -1 : (result > 0 ? 1 : 0);
}

// 对位 comparers.ts:117 compareFileExtensionsDefault：扩展名忽略大小写 numeric，再整名 numeric。
inline int compareFileExtensionsDefault(const QString &one, const QString &other)
{
    const QString oneExtension = extractExtension(one);
    const QString otherExtension = extractExtension(other);

    const int extensionResult =
        compareAndDisambiguateByLength(intlFileNameCollatorNumericCaseInsensitive(), oneExtension, otherExtension);
    if (extensionResult != 0)
        return extensionResult;
    return compareAndDisambiguateByLength(intlFileNameCollatorNumeric(), one, other);
}

// 对位 comparers.ts:130 compareFileExtensionsUpper：扩展名、大小写（大写先）、整名。
inline int compareFileExtensionsUpper(const QString &one, const QString &other)
{
    const QString oneExtension = extractExtension(one);
    const QString otherExtension = extractExtension(other);

    const int extensionResult =
        compareAndDisambiguateByLength(intlFileNameCollatorNumericCaseInsensitive(), oneExtension, otherExtension);
    if (extensionResult != 0)
        return extensionResult;

    const int caseResult = compareCaseUpperFirst(one, other);
    if (caseResult != 0)
        return caseResult;

    return compareAndDisambiguateByLength(intlFileNameCollatorNumeric(), one, other);
}

// 对位 comparers.ts:144 compareFileExtensionsLower：扩展名、大小写（小写先）、整名。
inline int compareFileExtensionsLower(const QString &one, const QString &other)
{
    const QString oneExtension = extractExtension(one);
    const QString otherExtension = extractExtension(other);

    const int extensionResult =
        compareAndDisambiguateByLength(intlFileNameCollatorNumericCaseInsensitive(), oneExtension, otherExtension);
    if (extensionResult != 0)
        return extensionResult;

    const int caseResult = compareCaseLowerFirst(one, other);
    if (caseResult != 0)
        return caseResult;

    return compareAndDisambiguateByLength(intlFileNameCollatorNumeric(), one, other);
}

// 对位 comparers.ts:158 compareFileExtensionsUnicode：扩展名（小写化）按 unicode，再整名按 unicode。
inline int compareFileExtensionsUnicode(const QString &one, const QString &other)
{
    const QString oneExtension = extractExtension(one).toLower();
    const QString otherExtension = extractExtension(other).toLower();

    if (oneExtension != otherExtension)
        return oneExtension < otherExtension ? -1 : 1;

    if (one != other)
        return one < other ? -1 : 1;

    return 0;
}

} // namespace comparers
} // namespace nextpilot::plotscope::foundation
