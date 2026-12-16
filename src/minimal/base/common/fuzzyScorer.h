// 对位基准 1.148.0 src/vs/base/common/fuzzyScorer.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/comparers.h"
#include "base/common/filters.h"
#include "base/common/hash.h"
#include "base/common/path.h"
#include "base/common/platform.h"
#include "base/common/strings.h"

#include <QList>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <tuple>
#include <vector>

namespace nextpilot::plotscope::base {

// 对位 VSCode `fuzzyScorer.ts:25 scoreFuzzy`：签名与参数顺序 1:1。
//   scoreFuzzy(target, query, queryLower, allowNonContiguousMatches)
// - target：被搜索文本（命令标题 / id / 分类 / 关键字拼接串）
// - query：查询串（原样，用于 camelCase / 首字符等需要原始大小写的奖励）
// - queryLower：query 的小写形式，由调用方预计算传入（对位基准缓存参数，内部不再重复小写化）
// - allowNonContiguousMatches：true 允许子序列跳字匹配；false 要求 query 是 target 的连续子串
//   （对位基准 doScoreFuzzy 中 targetLower.startsWith(queryLower, targetIndex) 的约束）
//
// 返回分数；-1 表示不匹配（对位基准 NO_MATCH=0 的哨兵语义，C++ 以负哨兵区分有效分）。
//
// 对位基准 `FuzzyScore = [score, number[] positions]`（fuzzyScorer.ts:16）：
// outPositions 非 null 时填入本次匹配的 target 下标（升序），与基准 positions 一致；
// 不匹配时不写入（保持调用方传入值不变）。
int scoreFuzzy(const QString &target, const QString &query, const QString &queryLower, bool allowNonContiguousMatches,
               QList<int> *outPositions = nullptr);

// 对位 fuzzyScorer.ts:16 FuzzyScore：`[score, number[] positions]`。
// 与 filters.ts:671 的 FuzzyScore（`[score, wordStart, ...matches]`）同名不同语义，
// 二者分属 fuzzyScorer 与 filters 命名空间，各按自身模块语义承载。
struct FuzzyScore
{
    int score;
    std::vector<int> positions;
};

// 对位 fuzzyScorer.ts:341 IItemScore。
struct IItemScore
{
    int score = 0;                                                            // 对位 :346 score
    std::optional<std::vector<foundation::filters::IMatch>> labelMatch;       // 对位 :351 labelMatch?
    std::optional<std::vector<foundation::filters::IMatch>> descriptionMatch; // 对位 :356 descriptionMatch?
};

// 对位 fuzzyScorer.ts:17 FuzzyScorerCache：缓存键（基准的字符串化 hash 键）到条目分数的映射。
using FuzzyScorerCache = std::map<int, IItemScore>;

// 对位 fuzzyScorer.ts:359 NO_ITEM_SCORE。
inline const IItemScore NO_ITEM_SCORE{};

// 对位 fuzzyScorer.ts:361 IItemAccessor<T>。
template <typename T> struct IItemAccessor
{
    virtual ~IItemAccessor() = default;
    virtual std::optional<QString> getItemLabel(const T &item) const = 0;       // 对位 :366
    virtual std::optional<QString> getItemDescription(const T &item) const = 0; // 对位 :371
    virtual std::optional<QString> getItemPath(const T &file) const = 0;        // 对位 :376
};

// 对位 fuzzyScorer.ts:379-381 分数档位。
inline constexpr int PATH_IDENTITY_SCORE = 1 << 18;
inline constexpr int LABEL_PREFIX_SCORE_THRESHOLD = 1 << 17;
inline constexpr int LABEL_SCORE_THRESHOLD = 1 << 16;

// 对位 fuzzyScorer.ts:383-388 缓存键分段常量。
inline const foundation::hash::ConstantStringHash
    ALLOW_NON_CONTIGUOUS_MATCHES_KEY_HASH(QStringLiteral("allowNonContiguousMatches"));
inline const foundation::hash::ConstantStringHash DESCRIPTION_KEY_HASH(QStringLiteral("description"));
inline const foundation::hash::ConstantStringHash LABEL_KEY_HASH(QStringLiteral("label"));
inline const foundation::hash::ConstantStringHash VALUES_KEY_HASH(QStringLiteral("values"));
inline const foundation::hash::ConstantStringHash
    EXPECT_CONTIGUOUS_MATCH_KEY_HASH(QStringLiteral("expectContiguousMatch"));
inline const foundation::hash::ConstantStringHash VALUE_KEY_HASH(QStringLiteral("value"));

// 对位 fuzzyScorer.ts:822 IPreparedQueryPiece。
struct IPreparedQueryPiece
{
    QString original;                   // 对位 :827
    QString originalLowercase;          // 对位 :828
    QString pathNormalized;             // 对位 :835
    QString normalized;                 // 对位 :841
    QString normalizedLowercase;        // 对位 :842
    bool expectContiguousMatch = false; // 对位 :849
};

// 对位 fuzzyScorer.ts:852 IPreparedQuery。
struct IPreparedQuery : IPreparedQueryPiece
{
    std::optional<std::vector<IPreparedQueryPiece>> values; // 对位 :857
    bool containsPathSeparator = false;                     // 对位 :862
};

// 对位 fuzzyScorer.ts:869 queryExpectsExactMatch(query)：被引号包裹的查询要求连续子串匹配。
inline bool queryExpectsExactMatch(const QString &query)
{
    return query.startsWith(QLatin1Char('"')) && query.endsWith(QLatin1Char('"'));
}

// 对位 fuzzyScorer.ts:877 MULTIPLE_QUERY_VALUES_SEPARATOR。
inline const QChar MULTIPLE_QUERY_VALUES_SEPARATOR = QLatin1Char(' ');

// 对位 fuzzyScorer.ts:920 normalizeQuery(original)：返回 {pathNormalized, normalized, normalizedLowercase}。
// 基准返回匿名对象，C++ 以元组承载同一三元组，不另立类型名。
inline std::tuple<QString, QString, QString> normalizeQuery(const QString &original)
{
    // Windows 侧把 / 归一成 sep，Posix 侧把 \ 归一成 sep，方便用户按另一侧的写法搜路径
    const QString pathNormalized = foundation::platform::isWindows
                                       ? QString(original).replace(QLatin1Char('/'), foundation::path::sep)
                                       : QString(original).replace(QLatin1Char('\\'), foundation::path::sep);

    QString normalized = pathNormalized;
    normalized.remove(QRegularExpression(QStringLiteral("[\\*\u2026\\s\"]")));
    // 去掉尾部的单个 # （部分语言服务把它当查询修饰符）
    if (normalized.size() > 1 && normalized.endsWith(QLatin1Char('#')))
        normalized.chop(1);

    return {pathNormalized, normalized, normalized.toLower()};
}

// 对位 fuzzyScorer.ts:878 prepareQuery(original)。
inline IPreparedQuery prepareQuery(const QString &original)
{
    const QString originalLowercase = original.toLower();
    const auto [pathNormalized, normalized, normalizedLowercase] = normalizeQuery(original);
    const bool containsPathSeparator = pathNormalized.contains(foundation::path::sep);
    const bool expectExactMatch = queryExpectsExactMatch(original);

    std::optional<std::vector<IPreparedQueryPiece>> values;

    const QStringList originalSplit = original.split(MULTIPLE_QUERY_VALUES_SEPARATOR);
    if (originalSplit.size() > 1)
    {
        for (const QString &originalPiece : originalSplit)
        {
            const bool expectExactMatchPiece = queryExpectsExactMatch(originalPiece);
            const auto [piecePathNormalized, pieceNormalized, pieceNormalizedLowercase] = normalizeQuery(originalPiece);

            if (!pieceNormalized.isEmpty())
            {
                if (!values)
                    values = std::vector<IPreparedQueryPiece>{};

                values->push_back(IPreparedQueryPiece{originalPiece, originalPiece.toLower(), piecePathNormalized,
                                                      pieceNormalized, pieceNormalizedLowercase,
                                                      expectExactMatchPiece});
            }
        }
    }

    IPreparedQuery result;
    result.original = original;
    result.originalLowercase = originalLowercase;
    result.pathNormalized = pathNormalized;
    result.normalized = normalized;
    result.normalizedLowercase = normalizedLowercase;
    result.values = std::move(values);
    result.containsPathSeparator = containsPathSeparator;
    result.expectContiguousMatch = expectExactMatch;
    return result;
}

// 对位 fuzzyScorer.ts:945 pieceToQuery：单个片段按其 original 重新准备查询。
inline IPreparedQuery pieceToQuery(const IPreparedQueryPiece &piece) { return prepareQuery(piece.original); }

// 对位 fuzzyScorer.ts:945 pieceToQuery：多个片段按分隔符拼回完整查询。
inline IPreparedQuery pieceToQuery(const std::vector<IPreparedQueryPiece> &pieces)
{
    QStringList originals;
    for (const IPreparedQueryPiece &piece : pieces)
        originals.push_back(piece.original);
    return prepareQuery(originals.join(MULTIPLE_QUERY_VALUES_SEPARATOR));
}

// 对位 fuzzyScorer.ts:391 getCacheHash(label, description, allowNonContiguousMatches, query)。
inline int getCacheHash(const QString &label, const std::optional<QString> &description, bool allowNonContiguousMatches,
                        const IPreparedQuery &query)
{
    int hashVal = foundation::hash::numberHash(foundation::hash::OBJECT_HASH_SEED, 0);
    hashVal = foundation::hash::stringHash(query.normalized, hashVal);

    // 保持 objectHash 的属性排序：每个查询片段一组字段
    hashVal = foundation::hash::numberHash(foundation::hash::OBJECT_HASH_SEED, hashVal);

    hashVal = ALLOW_NON_CONTIGUOUS_MATCHES_KEY_HASH.apply(hashVal);
    hashVal = foundation::hash::doHash(allowNonContiguousMatches, hashVal);

    hashVal = DESCRIPTION_KEY_HASH.apply(hashVal);
    hashVal =
        description ? foundation::hash::doHash(*description, hashVal) : foundation::hash::numberHash(937, hashVal);

    hashVal = LABEL_KEY_HASH.apply(hashVal);
    hashVal = foundation::hash::doHash(label, hashVal);

    hashVal = VALUES_KEY_HASH.apply(hashVal);
    hashVal = foundation::hash::numberHash(foundation::hash::ARRAY_HASH_SEED, hashVal);
    const std::vector<IPreparedQueryPiece> values =
        query.values ? *query.values : std::vector<IPreparedQueryPiece>{query};
    for (const IPreparedQueryPiece &value : values)
    {
        hashVal = foundation::hash::numberHash(foundation::hash::OBJECT_HASH_SEED, hashVal);
        hashVal = EXPECT_CONTIGUOUS_MATCH_KEY_HASH.apply(hashVal);
        hashVal = foundation::hash::doHash(value.expectContiguousMatch, hashVal);
        hashVal = VALUE_KEY_HASH.apply(hashVal);
        hashVal = foundation::hash::doHash(value.normalized, hashVal);
    }

    return hashVal;
}

// 对位 fuzzyScorer.ts:582 createMatches(offsets)：把命中下标合并成区间。
inline std::vector<foundation::filters::IMatch> createMatches(const std::optional<std::vector<int>> &offsets)
{
    std::vector<foundation::filters::IMatch> ret;
    if (!offsets)
        return ret;

    std::optional<foundation::filters::IMatch> last;
    for (const int pos : *offsets)
    {
        if (last && last->end == pos)
        {
            last->end += 1;
            ret.back() = *last;
        }
        else
        {
            last = foundation::filters::IMatch{pos, pos + 1};
            ret.push_back(*last);
        }
    }

    return ret;
}

// 对位 fuzzyScorer.ts:631 matchOverlaps(matchA, matchB)。
inline bool matchOverlaps(const foundation::filters::IMatch &matchA, const foundation::filters::IMatch &matchB)
{
    if (matchA.end < matchB.start)
        return false; // A 在 B 之前结束

    if (matchB.end < matchA.start)
        return false; // B 在 A 之前结束

    return true;
}

// 对位 fuzzyScorer.ts:601 normalizeMatches(matches)：按 start 排序并合并重叠区间。
inline std::vector<foundation::filters::IMatch> normalizeMatches(std::vector<foundation::filters::IMatch> matches)
{
    std::sort(
        matches.begin(), matches.end(),
        [](const foundation::filters::IMatch &a, const foundation::filters::IMatch &b) { return a.start - b.start; });

    std::vector<foundation::filters::IMatch> normalizedMatches;
    std::optional<foundation::filters::IMatch> currentMatch;
    for (const foundation::filters::IMatch &match : matches)
    {
        if (!currentMatch || !matchOverlaps(*currentMatch, match))
        {
            currentMatch = match;
            normalizedMatches.push_back(match);
        }
        else
        {
            currentMatch->start = std::min(currentMatch->start, match.start);
            currentMatch->end = std::max(currentMatch->end, match.end);
            normalizedMatches.back() = *currentMatch;
        }
    }

    return normalizedMatches;
}

// 对位 fuzzyScorer.ts:287 FuzzyScore2：`[score, IMatch[]]`，score 为 undefined 表示不匹配。
struct FuzzyScore2
{
    std::optional<int> score;                         // 对位 :287 score?: number
    std::vector<foundation::filters::IMatch> matches; // 对位 :287 IMatch[]
};

// 对位 fuzzyScorer.ts:289 NO_SCORE2。
inline const FuzzyScore2 NO_SCORE2{};

// 对位 fuzzyScorer.ts:324 doScoreFuzzy2Single。
inline FuzzyScore2 doScoreFuzzy2Single(const QString &target, const IPreparedQueryPiece &query, int patternStart,
                                       int wordStart)
{
    static const foundation::filters::FuzzyScoreOptions options{
        true, true}; // 对位 {firstMatchCanBeWeak: true, boostFullMatch: true}
    const std::optional<foundation::filters::FuzzyScore> score = foundation::filters::fuzzyScore(
        query.normalized, query.normalizedLowercase, patternStart, target, target.toLower(), wordStart, options);
    if (!score)
        return NO_SCORE2;

    return FuzzyScore2{(*score)[0], foundation::filters::createMatches(&*score)};
}

// 对位 fuzzyScorer.ts:303 doScoreFuzzy2Multiple：任一片段不匹配即整体不匹配。
inline FuzzyScore2 doScoreFuzzy2Multiple(const QString &target, const std::vector<IPreparedQueryPiece> &query,
                                         int patternStart, int wordStart)
{
    int totalScore = 0;
    std::vector<foundation::filters::IMatch> totalMatches;

    for (const IPreparedQueryPiece &queryPiece : query)
    {
        const FuzzyScore2 single = doScoreFuzzy2Single(target, queryPiece, patternStart, wordStart);
        if (!single.score)
            return NO_SCORE2;

        totalScore += *single.score;
        totalMatches.insert(totalMatches.end(), single.matches.begin(), single.matches.end());
    }

    return FuzzyScore2{totalScore, normalizeMatches(totalMatches)};
}

// 对位 fuzzyScorer.ts:291 scoreFuzzy2。基准入参是 `IPreparedQuery | IPreparedQueryPiece` 联合，
// C++ 以重载承载同一分派：多片段查询走向量分支，单片查询走单次打分。
inline FuzzyScore2 scoreFuzzy2(const QString &target, const IPreparedQuery &query, int patternStart = 0,
                               int wordStart = 0)
{
    if (query.values && query.values->size() > 1)
        return doScoreFuzzy2Multiple(target, *query.values, patternStart, wordStart);

    return doScoreFuzzy2Single(target, query, patternStart, wordStart);
}

inline FuzzyScore2 scoreFuzzy2(const QString &target, const IPreparedQueryPiece &query, int patternStart = 0,
                               int wordStart = 0)
{
    return doScoreFuzzy2Single(target, query, patternStart, wordStart);
}

// 对位 fuzzyScorer.ts:499 doScoreItemFuzzySingle。
inline IItemScore doScoreItemFuzzySingle(const QString &label, const std::optional<QString> &description,
                                         const std::optional<QString> &path, const IPreparedQueryPiece &query,
                                         bool preferLabelMatches, bool allowNonContiguousMatches)
{
    // 愿意优先按 label 打分，或没有 description 时
    if (preferLabelMatches || !description)
    {
        QList<int> labelPositions;
        const int labelScore = scoreFuzzy(label, query.normalized, query.normalizedLowercase,
                                          allowNonContiguousMatches && !query.expectContiguousMatch, &labelPositions);
        if (labelScore != -1)
        {
            // label 前缀命中给更高的基础分，让输入文件名时优先命中文件而非路径中间段
            const std::optional<std::vector<foundation::filters::IMatch>> labelPrefixMatch =
                foundation::filters::matchesPrefix(query.normalized, label);
            int baseScore = 0;
            if (labelPrefixMatch && !labelPrefixMatch->empty())
            {
                baseScore = LABEL_PREFIX_SCORE_THRESHOLD;

                // 短 label 再加权：query 在 label 中的占比越高分越高
                const int prefixLengthBoost =
                    static_cast<int>(std::lround((static_cast<double>(query.normalized.size()) / label.size()) * 100));
                baseScore += prefixLengthBoost;
            }
            else
            {
                baseScore = LABEL_SCORE_THRESHOLD;
            }

            IItemScore result;
            result.score = baseScore + labelScore;
            if (labelPrefixMatch && !labelPrefixMatch->empty())
                result.labelMatch = *labelPrefixMatch;
            else
            {
                std::vector<int> offsets;
                offsets.reserve(static_cast<size_t>(labelPositions.size()));
                for (const int pos : labelPositions)
                    offsets.push_back(pos);
                result.labelMatch = createMatches(offsets);
            }
            return result;
        }
    }

    // 有 description 时，把 description 与 label 拼在一起打分再拆回两侧
    if (description)
    {
        QString descriptionPrefix = *description;
        if (path)
            descriptionPrefix = QStringLiteral("%1%2").arg(*description, foundation::path::sep); // 按文件路径理解

        const int descriptionPrefixLength = descriptionPrefix.size();
        const QString descriptionAndLabel = descriptionPrefix + label;

        QList<int> labelDescriptionPositions;
        const int labelDescriptionScore =
            scoreFuzzy(descriptionAndLabel, query.normalized, query.normalizedLowercase,
                       allowNonContiguousMatches && !query.expectContiguousMatch, &labelDescriptionPositions);
        if (labelDescriptionScore != -1)
        {
            std::vector<int> offsets;
            offsets.reserve(static_cast<size_t>(labelDescriptionPositions.size()));
            for (const int pos : labelDescriptionPositions)
                offsets.push_back(pos);

            const std::vector<foundation::filters::IMatch> labelDescriptionMatches = createMatches(offsets);
            std::vector<foundation::filters::IMatch> labelMatch;
            std::vector<foundation::filters::IMatch> descriptionMatch;

            // 把合并区间按 descriptionPrefixLength 拆回 label 与 description
            for (const foundation::filters::IMatch &h : labelDescriptionMatches)
            {
                if (h.start < descriptionPrefixLength && h.end > descriptionPrefixLength)
                {
                    labelMatch.push_back({0, h.end - descriptionPrefixLength});
                    descriptionMatch.push_back({h.start, descriptionPrefixLength});
                }
                else if (h.start >= descriptionPrefixLength)
                {
                    labelMatch.push_back({h.start - descriptionPrefixLength, h.end - descriptionPrefixLength});
                }
                else
                {
                    descriptionMatch.push_back(h);
                }
            }

            IItemScore result;
            result.score = labelDescriptionScore;
            result.labelMatch = labelMatch;
            result.descriptionMatch = descriptionMatch;
            return result;
        }
    }

    return NO_ITEM_SCORE;
}

// 对位 fuzzyScorer.ts:467 doScoreItemFuzzyMultiple：多片段要求全部命中，命中区间合并归一。
inline IItemScore doScoreItemFuzzyMultiple(const QString &label, const std::optional<QString> &description,
                                           const std::optional<QString> &path,
                                           const std::vector<IPreparedQueryPiece> &query, bool preferLabelMatches,
                                           bool allowNonContiguousMatches)
{
    int totalScore = 0;
    std::vector<foundation::filters::IMatch> totalLabelMatches;
    std::vector<foundation::filters::IMatch> totalDescriptionMatches;

    for (const IPreparedQueryPiece &queryPiece : query)
    {
        const IItemScore score =
            doScoreItemFuzzySingle(label, description, path, queryPiece, preferLabelMatches, allowNonContiguousMatches);
        if (score.score == 0)
            return NO_ITEM_SCORE; // 单个片段不命中即整体不命中

        totalScore += score.score;
        if (score.labelMatch)
            totalLabelMatches.insert(totalLabelMatches.end(), score.labelMatch->begin(), score.labelMatch->end());

        if (score.descriptionMatch)
            totalDescriptionMatches.insert(totalDescriptionMatches.end(), score.descriptionMatch->begin(),
                                           score.descriptionMatch->end());
    }

    IItemScore result;
    result.score = totalScore;
    result.labelMatch = normalizeMatches(totalLabelMatches);
    result.descriptionMatch = normalizeMatches(totalDescriptionMatches);
    return result;
}

// 对位 fuzzyScorer.ts:450 doScoreItemFuzzy。
inline IItemScore doScoreItemFuzzy(const QString &label, const std::optional<QString> &description,
                                   const std::optional<QString> &path, const IPreparedQuery &query,
                                   bool allowNonContiguousMatches)
{
    const bool preferLabelMatches = !path || !query.containsPathSeparator;

    // 整条路径完全一致视为最高档命中
    if (path && (foundation::platform::isLinux ? query.pathNormalized == *path
                                               : foundation::strings::equalsIgnoreCase(query.pathNormalized, *path)))
    {
        IItemScore result;
        result.score = PATH_IDENTITY_SCORE;
        result.labelMatch = std::vector<foundation::filters::IMatch>{{0, static_cast<int>(label.size())}};
        if (description)
            result.descriptionMatch =
                std::vector<foundation::filters::IMatch>{{0, static_cast<int>(description->size())}};
        return result;
    }

    // 多片段打分
    if (query.values && query.values->size() > 1)
        return doScoreItemFuzzyMultiple(label, description, path, *query.values, preferLabelMatches,
                                        allowNonContiguousMatches);

    // 单片段打分
    return doScoreItemFuzzySingle(label, description, path, query, preferLabelMatches, allowNonContiguousMatches);
}

// 对位 fuzzyScorer.ts:421 scoreItemFuzzy。
template <typename T>
IItemScore scoreItemFuzzy(const T &item, const IPreparedQuery &query, bool allowNonContiguousMatches,
                          const IItemAccessor<T> &accessor, FuzzyScorerCache &cache)
{
    if (query.normalized.isEmpty())
        return NO_ITEM_SCORE; // 至少要有条目和查询

    const std::optional<QString> label = accessor.getItemLabel(item);
    if (!label || label->isEmpty())
        return NO_ITEM_SCORE; // 至少要有 label

    const std::optional<QString> description = accessor.getItemDescription(item);

    // 分数按 label + description + 是否允许跳字 + 查询归一值算出的 hash 缓存
    const int cacheHash = getCacheHash(*label, description, allowNonContiguousMatches, query);
    auto cached = cache.find(cacheHash);
    if (cached != cache.end())
        return cached->second;

    const IItemScore itemScore =
        doScoreItemFuzzy(*label, description, accessor.getItemPath(item), query, allowNonContiguousMatches);
    cache[cacheHash] = itemScore;

    return itemScore;
}

// 对位 fuzzyScorer.ts:745 compareByMatchLength。
inline int compareByMatchLength(const std::optional<std::vector<foundation::filters::IMatch>> &matchesA,
                                const std::optional<std::vector<foundation::filters::IMatch>> &matchesB)
{
    const bool aEmpty = !matchesA || matchesA->empty();
    const bool bEmpty = !matchesB || matchesB->empty();
    if (aEmpty && bEmpty)
        return 0; // 两侧都没有命中区间时不参与比较

    if (bEmpty)
        return -1;

    if (aEmpty)
        return 1;

    const int matchLengthA = matchesA->back().end - matchesA->front().start;
    const int matchLengthB = matchesB->back().end - matchesB->front().start;

    // 更短的命中区间排前
    return matchLengthA == matchLengthB ? 0 : (matchLengthB < matchLengthA ? 1 : -1);
}

// 对位 fuzzyScorer.ts:710 computeLabelAndDescriptionMatchDistance。
template <typename T>
int computeLabelAndDescriptionMatchDistance(const T &item, const IItemScore &score, const IItemAccessor<T> &accessor)
{
    int matchStart = -1;
    int matchEnd = -1;

    if (score.descriptionMatch && !score.descriptionMatch->empty())
        matchStart = score.descriptionMatch->front().start;
    else if (score.labelMatch && !score.labelMatch->empty())
        matchStart = score.labelMatch->front().start;

    if (score.labelMatch && !score.labelMatch->empty())
    {
        matchEnd = score.labelMatch->back().end;
        if (score.descriptionMatch && !score.descriptionMatch->empty())
        {
            const std::optional<QString> itemDescription = accessor.getItemDescription(item);
            if (itemDescription)
                matchEnd += itemDescription->size();
        }
    }
    else if (score.descriptionMatch && !score.descriptionMatch->empty())
    {
        matchEnd = score.descriptionMatch->back().end;
    }

    return matchEnd - matchStart;
}

// 对位 fuzzyScorer.ts:772 fallbackCompare。
template <typename T>
int fallbackCompare(const T &itemA, const T &itemB, const IPreparedQuery &query, const IItemAccessor<T> &accessor)
{
    const QString labelA = accessor.getItemLabel(itemA).value_or(QString());
    const QString labelB = accessor.getItemLabel(itemB).value_or(QString());

    const std::optional<QString> descriptionA = accessor.getItemDescription(itemA);
    const std::optional<QString> descriptionB = accessor.getItemDescription(itemB);

    const int labelDescriptionALength = labelA.size() + (descriptionA ? descriptionA->size() : 0);
    const int labelDescriptionBLength = labelB.size() + (descriptionB ? descriptionB->size() : 0);

    if (labelDescriptionALength != labelDescriptionBLength)
        return labelDescriptionALength - labelDescriptionBLength;

    // 路径更短的排前
    const std::optional<QString> pathA = accessor.getItemPath(itemA);
    const std::optional<QString> pathB = accessor.getItemPath(itemB);

    if (pathA && pathB && pathA->size() != pathB->size())
        return pathA->size() - pathB->size();

    // 同分同长时按 label / description / path 依次比较
    if (labelA != labelB)
        return foundation::comparers::compareAnything(labelA, labelB, query.normalized);

    if (descriptionA && descriptionB && *descriptionA != *descriptionB)
        return foundation::comparers::compareAnything(*descriptionA, *descriptionB, query.normalized);

    if (pathA && pathB && *pathA != *pathB)
        return foundation::comparers::compareAnything(*pathA, *pathB, query.normalized);

    return 0;
}

// 对位 fuzzyScorer.ts:648 compareItemsByFuzzyScore。
template <typename T>
int compareItemsByFuzzyScore(const T &itemA, const T &itemB, const IPreparedQuery &query,
                             bool allowNonContiguousMatches, const IItemAccessor<T> &accessor, FuzzyScorerCache &cache)
{
    const IItemScore itemScoreA = scoreItemFuzzy(itemA, query, allowNonContiguousMatches, accessor, cache);
    const IItemScore itemScoreB = scoreItemFuzzy(itemB, query, allowNonContiguousMatches, accessor, cache);

    const int scoreA = itemScoreA.score;
    const int scoreB = itemScoreB.score;

    // 1.) 整条路径完全一致的分最高
    if (scoreA == PATH_IDENTITY_SCORE || scoreB == PATH_IDENTITY_SCORE)
    {
        if (scoreA != scoreB)
            return scoreA == PATH_IDENTITY_SCORE ? -1 : 1;
    }

    // 2.) label 命中高于 label+description 命中
    if (scoreA > LABEL_SCORE_THRESHOLD || scoreB > LABEL_SCORE_THRESHOLD)
    {
        if (scoreA != scoreB)
            return scoreA > scoreB ? -1 : 1;

        // 非前缀命中时，更紧凑的 label 命中排前
        if (scoreA < LABEL_PREFIX_SCORE_THRESHOLD && scoreB < LABEL_PREFIX_SCORE_THRESHOLD)
        {
            const int comparedByMatchLength = compareByMatchLength(itemScoreA.labelMatch, itemScoreB.labelMatch);
            if (comparedByMatchLength != 0)
                return comparedByMatchLength;
        }

        // 更短的 label 排前
        const QString labelA = accessor.getItemLabel(itemA).value_or(QString());
        const QString labelB = accessor.getItemLabel(itemB).value_or(QString());
        if (labelA.size() != labelB.size())
            return labelA.size() - labelB.size();
    }

    // 3.) 按 label+description 分数比较
    if (scoreA != scoreB)
        return scoreA > scoreB ? -1 : 1;

    // 4.) 同分时 label 命中的排前
    const bool itemAHasLabelMatches = itemScoreA.labelMatch && !itemScoreA.labelMatch->empty();
    const bool itemBHasLabelMatches = itemScoreB.labelMatch && !itemScoreB.labelMatch->empty();
    if (itemAHasLabelMatches && !itemBHasLabelMatches)
        return -1;
    else if (itemBHasLabelMatches && !itemAHasLabelMatches)
        return 1;

    // 5.) 同分时更紧凑的 label + description 命中排前
    const int itemAMatchDistance = computeLabelAndDescriptionMatchDistance(itemA, itemScoreA, accessor);
    const int itemBMatchDistance = computeLabelAndDescriptionMatchDistance(itemB, itemScoreB, accessor);
    if (itemAMatchDistance && itemBMatchDistance && itemAMatchDistance != itemBMatchDistance)
        return itemBMatchDistance > itemAMatchDistance ? -1 : 1;

    // 6.) 同分时走兜底比较
    return fallbackCompare(itemA, itemB, query, accessor);
}

} // namespace nextpilot::plotscope::base
