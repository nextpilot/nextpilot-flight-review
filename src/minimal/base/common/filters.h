// 对位基准 1.148.0 src/vs/base/common/filters.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/strings.h"

#include <QString>

#include <functional>
#include <optional>
#include <vector>

namespace nextpilot::plotscope::foundation {
namespace filters {

// 对位 filters.ts:17 IMatch。
struct IMatch
{
    int start;
    int end;
};

// 对位 filters.ts:23 emptyMatches：空查询共用的匹配（不可改动）。
inline const std::vector<IMatch> emptyMatches{{0, 0}};

// 对位 filters.ts:671 FuzzyScore：`[score, wordStart, ...matches]`。
// 与 fuzzyScorer.ts:16 的 FuzzyScore（`[score, positions]`）同名不同语义，
// 二者分属 filters 与 fuzzyScorer 两个命名空间，按各自模块语义各自承载。
using FuzzyScore = std::vector<int>;

// 对位 filters.ts:12 IFilter：不匹配返回 nullopt（基准 `IMatch[] | null`）。
using IFilter =
    std::function<std::optional<std::vector<IMatch>>(const QString &word, const QString &wordToMatchAgainst)>;

// 对位 filters.ts:51 _matchesPrefix(ignoreCase, word, wordToMatchAgainst)。
inline std::optional<std::vector<IMatch>> _matchesPrefix(bool ignoreCase, const QString &word,
                                                         const QString &wordToMatchAgainst)
{
    if (wordToMatchAgainst.isEmpty() || wordToMatchAgainst.size() < word.size())
        return std::nullopt;

    const bool matches =
        ignoreCase ? strings::startsWithIgnoreCase(wordToMatchAgainst, word) : wordToMatchAgainst.indexOf(word) == 0;

    if (!matches)
        return std::nullopt;

    if (word.size() > 0)
        return std::vector<IMatch>{{0, word.size()}};
    return std::vector<IMatch>{};
}

// 对位 filters.ts:48 matchesStrictPrefix：_matchesPrefix.bind(undefined, false)。
inline const IFilter matchesStrictPrefix = [](const QString &word, const QString &wordToMatchAgainst) {
    return _matchesPrefix(false, word, wordToMatchAgainst);
};

// 对位 filters.ts:49 matchesPrefix：_matchesPrefix.bind(undefined, true)。
inline const IFilter matchesPrefix = [](const QString &word, const QString &wordToMatchAgainst) {
    return _matchesPrefix(true, word, wordToMatchAgainst);
};

// 对位 filters.ts:72 matchesContiguousSubString。
inline std::optional<std::vector<IMatch>> matchesContiguousSubString(const QString &word,
                                                                     const QString &wordToMatchAgainst)
{
    if (word.size() == 0)
        return emptyMatches;

    if (word.size() > wordToMatchAgainst.size())
        return std::nullopt;

    const int index = wordToMatchAgainst.toLower().indexOf(word.toLower());
    if (index == -1)
        return std::nullopt;

    return std::vector<IMatch>{{index, index + word.size()}};
}

// 对位 filters.ts:142 isUpper(code)。
inline bool isUpper(int code) { return code >= 'A' && code <= 'Z'; }

// 对位 filters.ts:205 join(head, tail)。
inline std::vector<IMatch> join(IMatch head, std::vector<IMatch> tail)
{
    if (tail.empty())
    {
        tail = {head};
    }
    else if (head.end == tail.front().start)
    {
        tail.front().start = head.start;
    }
    else
    {
        tail.insert(tail.begin(), head);
    }
    return tail;
}

// 对位 filters.ts:518 createMatches(score)：把 FuzzyScore 的命中下标还原成区间序列。
inline std::vector<IMatch> createMatches(const FuzzyScore *score)
{
    if (score == nullptr)
        return {};

    std::vector<IMatch> res;
    const int wordPos = (*score)[1];
    for (int i = static_cast<int>(score->size()) - 1; i > 1; i--)
    {
        const int pos = (*score)[i] + wordPos;
        if (!res.empty() && res.back().end == pos)
            res.back().end = pos + 1;
        else
            res.push_back({pos, pos + 1});
    }
    return res;
}

} // namespace filters
} // namespace nextpilot::plotscope::foundation
