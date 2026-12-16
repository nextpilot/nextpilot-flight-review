// 对位基准 1.148.0 src/vs/base/common/normalization.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include <QCache>
#include <QRegularExpression>
#include <QString>

namespace nextpilot::plotscope::foundation {
namespace normalization {

// 对位 normalization.ts:8 nfcCache / :13 nfdCache：有界缓存（基准 LRUCache(10000)）。
inline QCache<QString, QString> &nfcCache()
{
    static QCache<QString, QString> cache(10000);
    return cache;
}

inline QCache<QString, QString> &nfdCache()
{
    static QCache<QString, QString> cache(10000);
    return cache;
}

// 对位 normalization.ts:18 nonAsciiCharactersPattern。
inline const QRegularExpression &nonAsciiCharactersPattern()
{
    static const QRegularExpression re(QStringLiteral("[^\\u0000-\\u0080]"));
    return re;
}

// 对位 normalization.ts:19 normalize(str, form, normalizedCache)。
inline QString normalize(const QString &str, QString::NormalizationForm form, QCache<QString, QString> &normalizedCache)
{
    if (str.isEmpty())
        return str;

    if (const QString *cached = normalizedCache.object(str))
        return *cached;

    const QString res = nonAsciiCharactersPattern().match(str).hasMatch() ? str.normalized(form) : str;

    normalizedCache.insert(str, new QString(res));
    return res;
}

// 对位 normalization.ts:9 normalizeNFC(str)。
inline QString normalizeNFC(const QString &str) { return normalize(str, QString::NormalizationForm_C, nfcCache()); }

// 对位 normalization.ts:14 normalizeNFD(str)。
inline QString normalizeNFD(const QString &str) { return normalize(str, QString::NormalizationForm_D, nfdCache()); }

// 对位 normalization.ts:49 tryNormalizeToBase：NFD 去重音再转小写；
// 去重音会改变长度时退回原串再小写，保证下标不变。
inline QString tryNormalizeToBase(const QString &str)
{
    static QCache<QString, QString> cache(10000);
    static const QRegularExpression accentsRegex(QStringLiteral("[\\u0300-\\u036f]"));

    if (const QString *cached = cache.object(str))
        return *cached;

    QString noAccents = normalizeNFD(str);
    noAccents.remove(accentsRegex);
    const QString result = (noAccents.size() == str.size() ? noAccents : str).toLower();
    cache.insert(str, new QString(result));
    return result;
}

} // namespace normalization
} // namespace nextpilot::plotscope::foundation
