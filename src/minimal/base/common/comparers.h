// 对位基准 1.148.0 src/vs/base/common/comparers.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/filters.h"
#include "base/common/path.h"
#include "base/common/platform.h"

#include <QCollator>
#include <QString>
#include <QStringList>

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

} // namespace comparers
} // namespace nextpilot::plotscope::foundation
