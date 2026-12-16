// 对位基准 1.148.0 src/vs/base/common/filters.ts（本仓承载的子集，
// 成员与实现逐字移植并带基准行号；未承载成员属其它依赖组，随对应组增量补全）。
// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#pragma once

#include "base/common/charCode.h"
#include "base/common/naturalLanguage/korean.h"
#include "base/common/normalization.h"
#include "base/common/strings.h"

#include <QCache>
#include <QRegularExpression>
#include <QString>

#include <array>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <limits>
#include <map>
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
        return std::vector<IMatch>{{0, static_cast<int>(word.size())}};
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

    return std::vector<IMatch>{{index, index + static_cast<int>(word.size())}};
}

// 对位 filters.ts:89 matchesBaseContiguousSubString：去重音后按连续子串匹配。
inline std::optional<std::vector<IMatch>> matchesBaseContiguousSubString(const QString &word,
                                                                         const QString &wordToMatchAgainst)
{
    if (word.size() == 0)
        return emptyMatches;

    if (word.size() > wordToMatchAgainst.size())
        return std::nullopt;

    const QString normalizedWord = normalization::tryNormalizeToBase(word);
    const QString normalizedTarget = normalization::tryNormalizeToBase(wordToMatchAgainst);
    const int index = normalizedTarget.indexOf(normalizedWord);
    if (index == -1)
        return std::nullopt;

    return std::vector<IMatch>{{index, index + static_cast<int>(normalizedWord.size())}};
}

// 对位 filters.ts:142 isUpper(code)。
inline bool isUpper(int code) { return code >= 'A' && code <= 'Z'; }

// 对位 filters.ts:138 isLower(code)。
inline bool isLower(int code) { return code >= 'a' && code <= 'z'; }

// 对位 filters.ts:146 isNumber(code)。
inline bool isNumber(int code)
{
    return code >= static_cast<int>(CharCode::Digit0) && code <= static_cast<int>(CharCode::Digit9);
}

// 对位 filters.ts:150 isWhitespace(code)。
inline bool isWhitespace(int code)
{
    return code == static_cast<int>(CharCode::Space) || code == static_cast<int>(CharCode::Tab) ||
           code == static_cast<int>(CharCode::LineFeed) || code == static_cast<int>(CharCode::CarriageReturn);
}

// 对位 filters.ts:159 wordSeparators：按书写文本选取的自然词分隔符（monaco 词分隔符的子集）。
inline const QString &wordSeparators()
{
    static const QString separators = QStringLiteral("()[]{}<>`'\"-/;:,.?!");
    return separators;
}

// 对位 filters.ts:166 isWordSeparator(code)。
inline bool isWordSeparator(int code)
{
    if (isWhitespace(code))
        return true;
    return wordSeparators().contains(QChar(static_cast<ushort>(code)));
}

// 对位 filters.ts:170 charactersMatch(codeA, codeB)。
inline bool charactersMatch(int codeA, int codeB)
{
    return codeA == codeB || (isWordSeparator(codeA) && isWordSeparator(codeB));
}

// 对位 filters.ts:174 alternateCharsCache：按字符码缓存替代码序列（缓存"无替代"也记入）。
inline std::map<int, std::optional<std::vector<uint32_t>>> &alternateCharsCache()
{
    static std::map<int, std::optional<std::vector<uint32_t>>> cache;
    return cache;
}

// 对位 filters.ts:182 getAlternateCodes(code)：返回该字符必须按序全部命中的替代码序列。
inline std::optional<std::vector<uint32_t>> getAlternateCodes(int code)
{
    auto &cache = alternateCharsCache();
    if (const auto it = cache.find(code); it != cache.end())
        return it->second;

    const std::optional<std::vector<uint32_t>> codes = naturalLanguage::getKoreanAltChars(static_cast<uint32_t>(code));

    cache[code] = codes;
    return codes;
}

// 对位 filters.ts:201 isAlphanumeric(code)。
inline bool isAlphanumeric(int code) { return isLower(code) || isUpper(code) || isNumber(code); }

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

// 对位 filters.ts:216 nextAnchor(camelCaseWord, start)：从 start 起第一个驼峰锚点。
inline int nextAnchor(const QString &camelCaseWord, int start)
{
    for (int i = start; i < camelCaseWord.size(); i++)
    {
        const int c = camelCaseWord.at(i).unicode();
        if (isUpper(c) || isNumber(c) || (i > 0 && !isAlphanumeric(camelCaseWord.at(i - 1).unicode())))
            return i;
    }
    return camelCaseWord.size();
}

// 对位 filters.ts:226 _matchesCamelCase(word, camelCaseWord, i, j)。
inline std::optional<std::vector<IMatch>> _matchesCamelCase(const QString &word, const QString &camelCaseWord, int i,
                                                            int j)
{
    if (i == word.size())
        return std::vector<IMatch>{};
    else if (j == camelCaseWord.size())
        return std::nullopt;
    else if (word.at(i) != camelCaseWord.at(j).toLower())
        return std::nullopt;

    std::optional<std::vector<IMatch>> result;
    int nextUpperIndex = j + 1;
    result = _matchesCamelCase(word, camelCaseWord, i + 1, j + 1);
    while (!result && (nextUpperIndex = nextAnchor(camelCaseWord, nextUpperIndex)) < camelCaseWord.size())
    {
        result = _matchesCamelCase(word, camelCaseWord, i + 1, nextUpperIndex);
        nextUpperIndex++;
    }
    if (!result)
        return std::nullopt;
    return join(IMatch{j, j + 1}, *result);
}

// 对位 filters.ts:245 ICamelCaseAnalysis。
struct ICamelCaseAnalysis
{
    double upperPercent;
    double lowerPercent;
    double alphaPercent;
    double numericPercent;
};

// 对位 filters.ts:254 analyzeCamelCaseWord(word)：避免对不像驼峰词的串跑驼峰匹配。
inline ICamelCaseAnalysis analyzeCamelCaseWord(const QString &word)
{
    double upper = 0;
    double lower = 0;
    double alpha = 0;
    double numeric = 0;

    for (int i = 0; i < word.size(); i++)
    {
        const int code = word.at(i).unicode();

        if (isUpper(code))
            upper++;
        if (isLower(code))
            lower++;
        if (isAlphanumeric(code))
            alpha++;
        if (isNumber(code))
            numeric++;
    }

    const double length = word.size();
    return {upper / length, lower / length, alpha / length, numeric / length};
}

// 对位 filters.ts:274 isUpperCaseWord(analysis)。
inline bool isUpperCaseWord(const ICamelCaseAnalysis &analysis)
{
    return analysis.lowerPercent == 0 && analysis.upperPercent > 0.6;
}

// 对位 filters.ts:279 isCamelCaseWord(analysis)。
inline bool isCamelCaseWord(const ICamelCaseAnalysis &analysis)
{
    return analysis.lowerPercent > 0.2 && analysis.upperPercent < 0.8 && analysis.alphaPercent > 0.6 &&
           analysis.numericPercent < 0.2;
}

// 对位 filters.ts:286 isCamelCasePattern(word)：避免对不像驼峰模式的串跑驼峰匹配。
inline bool isCamelCasePattern(const QString &word)
{
    int upper = 0;
    int lower = 0;
    int whitespace = 0;

    for (int i = 0; i < word.size(); i++)
    {
        const int code = word.at(i).unicode();

        if (isUpper(code))
            upper++;
        if (isLower(code))
            lower++;
        if (isWhitespace(code))
            whitespace++;
    }

    if ((upper == 0 || lower == 0) && whitespace == 0)
        return word.size() <= 30;

    return upper <= 5;
}

// 对位 filters.ts:304 matchesCamelCase(word, camelCaseWord)。
inline std::optional<std::vector<IMatch>> matchesCamelCase(const QString &word, const QString &camelCaseWordIn)
{
    if (camelCaseWordIn.isEmpty())
        return std::nullopt;

    QString camelCaseWord = camelCaseWordIn.trimmed();

    if (camelCaseWord.size() == 0)
        return std::nullopt;

    if (!isCamelCasePattern(word))
        return std::nullopt;

    if (camelCaseWord.size() > 60)
        camelCaseWord = camelCaseWord.left(60);

    const ICamelCaseAnalysis analysis = analyzeCamelCaseWord(camelCaseWord);

    if (!isCamelCaseWord(analysis))
    {
        if (!isUpperCaseWord(analysis))
            return std::nullopt;

        camelCaseWord = camelCaseWord.toLower();
    }

    const QString lowerWord = word.toLower();
    std::optional<std::vector<IMatch>> result;
    int i = 0;

    while (i < camelCaseWord.size() && !(result = _matchesCamelCase(lowerWord, camelCaseWord, 0, i)))
        i = nextAnchor(camelCaseWord, i + 1);

    return result;
}

// 对位 filters.ts:376 cloneMatches(matches)。
inline std::optional<std::vector<IMatch>> cloneMatches(const std::optional<std::vector<IMatch>> &matches)
{
    if (!matches)
        return std::nullopt;

    std::vector<IMatch> result;
    result.reserve(matches->size());
    for (const IMatch &m : *matches)
        result.push_back({m.start, m.end});
    return result;
}

// 对位 filters.ts:455 nextWord(word, start)。
inline int nextWord(const QString &word, int start)
{
    for (int i = start; i < word.size(); i++)
    {
        if (isWordSeparator(word.at(i).unicode()) || (i > 0 && isWordSeparator(word.at(i - 1).unicode())))
            return i;
    }
    return word.size();
}

// 对位 filters.ts:364 memo：单词下标 × (目标长 + 1) + 目标下标 → 记忆化结果（nullopt 也是有效缓存值）。
using MatchesMemo = std::map<int, std::optional<std::vector<IMatch>>>;

// 对位 filters.ts:387 _matchesWords。
inline std::optional<std::vector<IMatch>> _matchesWords(const QString &word, const QString &target, int wordIndex,
                                                        int targetIndex, bool contiguous, MatchesMemo &memo);

// 对位 filters.ts:406 _matchesWordsCompute。
inline std::optional<std::vector<IMatch>> _matchesWordsCompute(const QString &word, const QString &target,
                                                               int wordIndex, int targetIndex, bool contiguous,
                                                               MatchesMemo &memo)
{
    int targetIndexOffset = 0;

    if (!charactersMatch(word.at(wordIndex).unicode(), target.at(targetIndex).unicode()))
    {
        // 先校验替代字符（越界的替代码按不匹配处理）
        const std::optional<std::vector<uint32_t>> altChars = getAlternateCodes(word.at(wordIndex).unicode());
        if (!altChars)
            return std::nullopt;
        for (int k = 0; k < static_cast<int>(altChars->size()); k++)
        {
            const int altIndex = targetIndex + k;
            if (altIndex >= target.size())
                return std::nullopt;
            if (!charactersMatch(static_cast<int>((*altChars)[k]), target.at(altIndex).unicode()))
                return std::nullopt;
        }
        targetIndexOffset += static_cast<int>(altChars->size()) - 1;
    }

    std::optional<std::vector<IMatch>> result;
    int nextWordIndex = targetIndex + targetIndexOffset + 1;
    result = _matchesWords(word, target, wordIndex + 1, nextWordIndex, contiguous, memo);
    if (!contiguous)
    {
        while (!result && (nextWordIndex = nextWord(target, nextWordIndex)) < target.size())
        {
            result = _matchesWords(word, target, wordIndex + 1, nextWordIndex, contiguous, memo);
            nextWordIndex++;
        }
    }

    if (!result)
        return std::nullopt;

    // 字符不完全一致时必须是同义词分隔符（见 charactersMatch）；此时不计入命中区间但保留结果。
    if (word.at(wordIndex) != target.at(targetIndex))
    {
        const std::optional<std::vector<uint32_t>> altChars = getAlternateCodes(word.at(wordIndex).unicode());
        if (!altChars)
            return result;
        for (int k = 0; k < static_cast<int>(altChars->size()); k++)
        {
            const int altIndex = targetIndex + k;
            if (altIndex >= target.size() || (*altChars)[k] != static_cast<uint32_t>(target.at(altIndex).unicode()))
                return result;
        }
    }

    return join(IMatch{targetIndex, targetIndex + targetIndexOffset + 1}, *result);
}

inline std::optional<std::vector<IMatch>> _matchesWords(const QString &word, const QString &target, int wordIndex,
                                                        int targetIndex, bool contiguous, MatchesMemo &memo)
{
    if (wordIndex == word.size())
        return std::vector<IMatch>{};
    else if (targetIndex == target.size())
        return std::nullopt;

    const int memoKey = wordIndex * (target.size() + 1) + targetIndex;
    if (const auto it = memo.find(memoKey); it != memo.end())
    {
        // 调用方（join）会改写返回数组，缓存命中一律返回副本。
        return cloneMatches(it->second);
    }

    const std::optional<std::vector<IMatch>> computed =
        _matchesWordsCompute(word, target, wordIndex, targetIndex, contiguous, memo);
    memo[memoKey] = cloneMatches(computed);
    return computed;
}

// 对位 filters.ts:350 matchesWords(word, target, contiguous)。
inline std::optional<std::vector<IMatch>> matchesWords(const QString &wordIn, const QString &targetIn,
                                                       bool contiguous = false)
{
    if (targetIn.isEmpty())
        return std::nullopt;

    const QString word = normalization::tryNormalizeToBase(wordIn);
    const QString target = normalization::tryNormalizeToBase(targetIn);

    std::optional<std::vector<IMatch>> result;
    int targetIndex = 0;

    MatchesMemo memo;
    while (targetIndex < target.size())
    {
        result = _matchesWords(word, target, 0, targetIndex, contiguous, memo);
        if (result)
            break;
        targetIndex = nextWord(target, targetIndex + 1);
    }

    return result;
}

// 对位 filters.ts:34 or(...filter)：返回按给定顺序取第一个命中结果的筛选器。
// `or` 是 C++ 替代记号，无法同名，按语言限制改用 `orFilter`（语义与参数次序不变）。
inline IFilter orFilter(std::initializer_list<IFilter> filters)
{
    return [filters](const QString &word, const QString &wordToMatchAgainst) -> std::optional<std::vector<IMatch>> {
        for (const IFilter &filter : filters)
        {
            const std::optional<std::vector<IMatch>> match = filter(word, wordToMatchAgainst);
            if (match)
                return match;
        }
        return std::nullopt;
    };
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

// 对位 filters.ts:660 Arrow：回溯箭头。
enum class Arrow
{
    Diag = 1,
    Left = 2,
    LeftLeft = 3
};

// 对位 filters.ts:536 _maxLen。
inline constexpr int _maxLen = 128;

// 对位 filters.ts:558-563 打分工作区：min/max 词匹配位置与三张 (_maxLen+1)×(_maxLen+1) 表。
// 基准是模块级可变数组，C++ 以同尺寸零初始化数组承载同一份共享工作区。
inline std::array<int, 2 * _maxLen + 1> _minWordMatchPos{};
inline std::array<int, 2 * _maxLen + 1> _maxWordMatchPos{};
inline std::array<std::array<int, _maxLen + 1>, _maxLen + 1> _diag{};
inline std::array<std::array<int, _maxLen + 1>, _maxLen + 1> _table{};
inline std::array<std::array<int, _maxLen + 1>, _maxLen + 1> _arrows{};

// 对位 filters.ts:593 isSeparatorAtPos(value, index)。
inline bool isSeparatorAtPos(const QString &value, int index)
{
    if (index < 0 || index >= value.size())
        return false;

    switch (static_cast<CharCode>(value.at(index).unicode()))
    {
        case CharCode::Underline:
        case CharCode::Dash:
        case CharCode::Period:
        case CharCode::Space:
        case CharCode::Slash:
        case CharCode::Backslash:
        case CharCode::SingleQuote:
        case CharCode::DoubleQuote:
        case CharCode::Colon:
        case CharCode::DollarSign:
        case CharCode::LessThan:
        case CharCode::GreaterThan:
        case CharCode::OpenParen:
        case CharCode::CloseParen:
        case CharCode::OpenSquareBracket:
        case CharCode::CloseSquareBracket:
        case CharCode::OpenCurlyBrace: return true;
        default:
            // 粗判 emoji：emoji 也算分隔位置
            return strings::isEmojiImprecise(value.at(index).unicode());
    }
}

// 对位 filters.ts:628 isWhitespaceAtPos(value, index)。
inline bool isWhitespaceAtPos(const QString &value, int index)
{
    if (index < 0 || index >= value.size())
        return false;

    const ushort code = value.at(index).unicode();
    return code == static_cast<ushort>(CharCode::Space) || code == static_cast<ushort>(CharCode::Tab);
}

// 对位 filters.ts:642 isUpperCaseAtPos(pos, word, wordLow)。
inline bool isUpperCaseAtPos(int pos, const QString &word, const QString &wordLow)
{
    return word.at(pos) != wordLow.at(pos);
}

// 对位 filters.ts:646 isPatternInWord(patternLow, patternPos, patternLen, wordLow, wordPos, wordLen,
// fillMinWordPosArr)：pattern 的字符能否在 word 内按序出现。
inline bool isPatternInWord(const QString &patternLow, int patternPos, int patternLen, const QString &wordLow,
                            int wordPos, int wordLen, bool fillMinWordPosArr = false)
{
    while (patternPos < patternLen && wordPos < wordLen)
    {
        if (patternLow.at(patternPos) == wordLow.at(wordPos))
        {
            if (fillMinWordPosArr)
                _minWordMatchPos[static_cast<size_t>(patternPos)] = wordPos; // 记下该 pattern 位置的最小词位置
            patternPos += 1;
        }
        wordPos += 1;
    }
    return patternPos == patternLen; // pattern 必须耗尽
}

// 对位 filters.ts:684 FuzzyScoreOptions。
// 基准的默认值是静态属性 `FuzzyScoreOptions.default`；`default` 是 C++ 关键字，
// 按语言限制改用 `Default`（同一静态默认值，仅首字母大小写适配）。
struct FuzzyScoreOptions
{
    bool firstMatchCanBeWeak;
    bool boostFullMatch;

    static const FuzzyScoreOptions &
    Default(); // 对位 :686 default = { boostFullMatch: true, firstMatchCanBeWeak: false }
};

inline const FuzzyScoreOptions &FuzzyScoreOptions::Default()
{
    static const FuzzyScoreOptions instance{false, true};
    return instance;
}

// 对位 filters.ts:850 _fillInMaxWordMatchPos。
inline void _fillInMaxWordMatchPos(int patternLen, int wordLen, int patternStart, int wordStart,
                                   const QString &patternLow, const QString &wordLow)
{
    int patternPos = patternLen - 1;
    int wordPos = wordLen - 1;
    while (patternPos >= patternStart && wordPos >= wordStart)
    {
        if (patternLow.at(patternPos) == wordLow.at(wordPos))
        {
            _maxWordMatchPos[static_cast<size_t>(patternPos)] = wordPos;
            patternPos--;
        }
        wordPos--;
    }
}

// 对位 filters.ts:862 _doScore：单个格点的打分（前缀/大写/分隔位置各有加成与惩罚）。
inline int _doScore(const QString &pattern, const QString &patternLow, int patternPos, int patternStart,
                    const QString &word, const QString &wordLow, int wordPos, int wordLen, int wordStart,
                    bool newMatchStart, std::array<bool, 1> &outFirstMatchStrong)
{
    if (patternLow.at(patternPos) != wordLow.at(wordPos))
        return std::numeric_limits<int>::min();

    int score = 1;
    bool isGapLocation = false;
    if (wordPos == (patternPos - patternStart))
    {
        // 公共前缀
        score = pattern.at(patternPos) == word.at(wordPos) ? 7 : 5;
    }
    else if (isUpperCaseAtPos(wordPos, word, wordLow) &&
             (wordPos == 0 || !isUpperCaseAtPos(wordPos - 1, word, wordLow)))
    {
        // 命中大写字母
        score = pattern.at(patternPos) == word.at(wordPos) ? 7 : 5;
        isGapLocation = true;
    }
    else if (isSeparatorAtPos(wordLow, wordPos) && (wordPos == 0 || !isSeparatorAtPos(wordLow, wordPos - 1)))
    {
        // 命中分隔符
        score = 5;
    }
    else if (isSeparatorAtPos(wordLow, wordPos - 1) || isWhitespaceAtPos(wordLow, wordPos - 1))
    {
        // 紧随分隔符之后
        score = 5;
        isGapLocation = true;
    }

    if (score > 1 && patternPos == patternStart)
        outFirstMatchStrong[0] = true;

    if (!isGapLocation)
        isGapLocation = isUpperCaseAtPos(wordPos, word, wordLow) || isSeparatorAtPos(wordLow, wordPos - 1) ||
                        isWhitespaceAtPos(wordLow, wordPos - 1);

    if (patternPos == patternStart)
    {
        // pattern 首字符落在非词首位置：按是否存在前置空隙扣分
        if (wordPos > wordStart)
            score -= isGapLocation ? 3 : 5;
    }
    else
    {
        if (newMatchStart)
            score += isGapLocation ? 2 : 0; // 新一段匹配的起点
        else
            score += isGapLocation ? 0 : 1; // 连续匹配的小幅加成
    }

    if (wordPos + 1 == wordLen)
    {
        // 词尾统一按"后面有空隙"处理，抹平命中末字符的额外优势
        score -= isGapLocation ? 3 : 5;
    }

    return score;
}

// 对位 filters.ts:698 fuzzyScore(pattern, patternLow, patternStart, word, wordLow, wordStart, options)。
inline std::optional<FuzzyScore> fuzzyScore(const QString &pattern, const QString &patternLow, int patternStart,
                                            const QString &word, const QString &wordLow, int wordStart,
                                            const FuzzyScoreOptions &options = FuzzyScoreOptions::Default())
{
    const int patternLen = pattern.size() > _maxLen ? _maxLen : pattern.size();
    const int wordLen = word.size() > _maxLen ? _maxLen : word.size();

    if (patternStart >= patternLen || wordStart >= wordLen || (patternLen - patternStart) > (wordLen - wordStart))
        return std::nullopt;

    // 先简单确认 pattern 的字符按序都在 word 里，否则不可能匹配
    if (!isPatternInWord(patternLow, patternStart, patternLen, wordLow, wordStart, wordLen, true))
        return std::nullopt;

    // 为每个 pattern 位置求最大可匹配词位置（最小位置已在上一步填好）
    _fillInMaxWordMatchPos(patternLen, wordLen, patternStart, wordStart, patternLow, wordLow);

    int row = 1;
    int column = 1;
    int patternPos = patternStart;
    int wordPos = wordStart;

    std::array<bool, 1> hasStrongFirstMatch{false};

    // 一定会有匹配，开始填表
    for (row = 1, patternPos = patternStart; patternPos < patternLen; row++, patternPos++)
    {
        // 把搜索面收窄到可能的词位置与下一行的可达范围
        const int minWordMatchPos = _minWordMatchPos[static_cast<size_t>(patternPos)];
        const int maxWordMatchPos = _maxWordMatchPos[static_cast<size_t>(patternPos)];
        const int nextMaxWordMatchPos =
            (patternPos + 1 < patternLen ? _maxWordMatchPos[static_cast<size_t>(patternPos + 1)] : wordLen);

        for (column = minWordMatchPos - wordStart + 1, wordPos = minWordMatchPos; wordPos < nextMaxWordMatchPos;
             column++, wordPos++)
        {
            int score = std::numeric_limits<int>::min();
            bool canComeDiag = false;

            if (wordPos <= maxWordMatchPos)
            {
                score = _doScore(pattern, patternLow, patternPos, patternStart, word, wordLow, wordPos, wordLen,
                                 wordStart, _diag[static_cast<size_t>(row - 1)][static_cast<size_t>(column - 1)] == 0,
                                 hasStrongFirstMatch);
            }

            int diagScore = 0;
            if (score != std::numeric_limits<int>::min())
            {
                canComeDiag = true;
                diagScore = score + _table[static_cast<size_t>(row - 1)][static_cast<size_t>(column - 1)];
            }

            const bool canComeLeft = wordPos > minWordMatchPos;
            const int leftScore =
                canComeLeft ? _table[static_cast<size_t>(row)][static_cast<size_t>(column - 1)] +
                                  (_diag[static_cast<size_t>(row)][static_cast<size_t>(column - 1)] > 0 ? -5 : 0)
                            : 0; // 空隙起点惩罚

            const bool canComeLeftLeft =
                wordPos > minWordMatchPos + 1 && _diag[static_cast<size_t>(row)][static_cast<size_t>(column - 1)] > 0;
            const int leftLeftScore =
                canComeLeftLeft ? _table[static_cast<size_t>(row)][static_cast<size_t>(column - 2)] +
                                      (_diag[static_cast<size_t>(row)][static_cast<size_t>(column - 2)] > 0 ? -5 : 0)
                                : 0; // 空隙起点惩罚

            if (canComeLeftLeft && (!canComeLeft || leftLeftScore >= leftScore) &&
                (!canComeDiag || leftLeftScore >= diagScore))
            {
                // 跳过对角选择 left-left，意味着匹配在词中更靠前
                _table[static_cast<size_t>(row)][static_cast<size_t>(column)] = leftLeftScore;
                _arrows[static_cast<size_t>(row)][static_cast<size_t>(column)] = static_cast<int>(Arrow::LeftLeft);
                _diag[static_cast<size_t>(row)][static_cast<size_t>(column)] = 0;
            }
            else if (canComeLeft && (!canComeDiag || leftScore >= diagScore))
            {
                // 跳过对角选择 left，同样意味着匹配更靠前
                _table[static_cast<size_t>(row)][static_cast<size_t>(column)] = leftScore;
                _arrows[static_cast<size_t>(row)][static_cast<size_t>(column)] = static_cast<int>(Arrow::Left);
                _diag[static_cast<size_t>(row)][static_cast<size_t>(column)] = 0;
            }
            else if (canComeDiag)
            {
                _table[static_cast<size_t>(row)][static_cast<size_t>(column)] = diagScore;
                _arrows[static_cast<size_t>(row)][static_cast<size_t>(column)] = static_cast<int>(Arrow::Diag);
                _diag[static_cast<size_t>(row)][static_cast<size_t>(column)] =
                    _diag[static_cast<size_t>(row - 1)][static_cast<size_t>(column - 1)] + 1;
            }
            else
            {
                throw Error("not possible");
            }
        }
    }

    if (!hasStrongFirstMatch[0] && !options.firstMatchCanBeWeak)
        return std::nullopt;

    row--;
    column--;

    FuzzyScore result;
    result.push_back(_table[static_cast<size_t>(row)][static_cast<size_t>(column)]);
    result.push_back(wordStart);

    int backwardsDiagLength = 0;
    int maxMatchColumn = 0;

    while (row >= 1)
    {
        // 先找到向上对角回溯的列
        int diagColumn = column;
        do
        {
            const int arrow = _arrows[static_cast<size_t>(row)][static_cast<size_t>(diagColumn)];
            if (arrow == static_cast<int>(Arrow::LeftLeft))
                diagColumn = diagColumn - 2;
            else if (arrow == static_cast<int>(Arrow::Left))
                diagColumn = diagColumn - 1;
            else
                break; // 找到对角
        } while (diagColumn >= 1);

        // 若反向对角能给出更好的连续匹配，则推翻正向决策
        if (backwardsDiagLength > 1 // 仅在可形成 3 字符连续匹配时
            && patternLow.at(patternStart + row - 1) == wordLow.at(wordStart + column - 1) // 且对角可连续
            && !isUpperCaseAtPos(diagColumn + wordStart - 1, word, wordLow)                // 且正向选的对角不是大写
            && backwardsDiagLength + 1 > _diag[static_cast<size_t>(row)][static_cast<size_t>(diagColumn)])
        {
            diagColumn = column;
        }

        if (diagColumn == column)
            backwardsDiagLength++; // 连续匹配
        else
            backwardsDiagLength = 1;

        if (!maxMatchColumn)
            maxMatchColumn = diagColumn; // 记住最后一个命中列

        row--;
        column = diagColumn - 1;
        result.push_back(column);
    }

    if (wordLen - wordStart == patternLen && options.boostFullMatch)
        result[0] += 2; // 整词匹配给出总命中加成

    // 每个跳过的词字符扣 1 分
    const int skippedCharsCount = maxMatchColumn - patternLen;
    result[0] -= skippedCharsCount;

    return result;
}

// 对位 filters.ts:977 nextTypoPermutation(pattern, patternPos)：交换相邻两个字符。
inline std::optional<QString> nextTypoPermutation(const QString &pattern, int patternPos)
{
    if (patternPos + 1 >= pattern.size())
        return std::nullopt;

    const QChar swap1 = pattern.at(patternPos);
    const QChar swap2 = pattern.at(patternPos + 1);

    if (swap1 == swap2)
        return std::nullopt;

    return pattern.left(patternPos) + swap2 + swap1 + pattern.mid(patternPos + 2);
}

// 对位 filters.ts:944 fuzzyScoreWithPermutations。
inline std::optional<FuzzyScore> fuzzyScoreWithPermutations(const QString &pattern, const QString &lowPattern,
                                                            int patternPos, const QString &word, const QString &lowWord,
                                                            int wordPos, bool aggressive,
                                                            const FuzzyScoreOptions *options)
{
    const FuzzyScoreOptions resolved = options ? *options : FuzzyScoreOptions::Default();
    std::optional<FuzzyScore> top = fuzzyScore(pattern, lowPattern, patternPos, word, lowWord, wordPos, resolved);

    if (top && !aggressive)
        return top; // 非激进模式命中即返回

    if (pattern.size() >= 3)
    {
        // pattern 足够长时试少量（最多 7 个）相邻交换，找更好的对齐
        const int tries = std::min<int>(7, static_cast<int>(pattern.size()) - 1);
        for (int movingPatternPos = patternPos + 1; movingPatternPos < tries; movingPatternPos++)
        {
            const std::optional<QString> newPattern = nextTypoPermutation(pattern, movingPatternPos);
            if (newPattern)
            {
                const std::optional<FuzzyScore> candidate =
                    fuzzyScore(*newPattern, newPattern->toLower(), patternPos, word, lowWord, wordPos, resolved);
                if (candidate)
                {
                    FuzzyScore adjusted = *candidate;
                    adjusted[0] -= 3; // 置换惩罚
                    if (!top || adjusted[0] > (*top)[0])
                        top = adjusted;
                }
            }
        }
    }

    return top;
}

// 对位 filters.ts:936 fuzzyScoreGracefulAggressive。
inline std::optional<FuzzyScore> fuzzyScoreGracefulAggressive(const QString &pattern, const QString &lowPattern,
                                                              int patternPos, const QString &word,
                                                              const QString &lowWord, int wordPos,
                                                              const FuzzyScoreOptions *options = nullptr)
{
    return fuzzyScoreWithPermutations(pattern, lowPattern, patternPos, word, lowWord, wordPos, true, options);
}

// 对位 filters.ts:940 fuzzyScoreGraceful。
inline std::optional<FuzzyScore> fuzzyScoreGraceful(const QString &pattern, const QString &lowPattern, int patternPos,
                                                    const QString &word, const QString &lowWord, int wordPos,
                                                    const FuzzyScoreOptions *options = nullptr)
{
    return fuzzyScoreWithPermutations(pattern, lowPattern, patternPos, word, lowWord, wordPos, false, options);
}

// 对位 filters.ts:505 anyScore：从 patternPos 起最多试 13 个起点，取首个命中。
inline FuzzyScore anyScore(const QString &pattern, const QString &lowPattern, int patternPos, const QString &word,
                           const QString &lowWord, int wordPos)
{
    const int max = std::min<int>(13, static_cast<int>(pattern.size()));
    for (; patternPos < max; patternPos++)
    {
        static const FuzzyScoreOptions options{true, true}; // 对位 {firstMatchCanBeWeak: true, boostFullMatch: true}
        const std::optional<FuzzyScore> result =
            fuzzyScore(pattern, lowPattern, patternPos, word, lowWord, wordPos, options);
        if (result)
            return *result;
    }
    return FuzzyScore{0, wordPos};
}

// 对位 filters.ts:500 matchesFuzzy2(pattern, word)。
inline std::optional<std::vector<IMatch>> matchesFuzzy2(const QString &pattern, const QString &word)
{
    static const FuzzyScoreOptions options{true, true}; // 对位 {firstMatchCanBeWeak: true, boostFullMatch: true}
    const std::optional<FuzzyScore> score = fuzzyScore(pattern, pattern.toLower(), 0, word, word.toLower(), 0, options);
    if (!score)
        return std::nullopt;
    return createMatches(&*score);
}

// 对位 filters.ts:110 matchesSubString(word, wordToMatchAgainst)。
inline std::optional<std::vector<IMatch>> matchesSubString(const QString &word, const QString &wordToMatchAgainst);

// 对位 filters.ts:118 _matchesSubString(word, wordToMatchAgainst, i, j)。
inline std::optional<std::vector<IMatch>> _matchesSubString(const QString &word, const QString &wordToMatchAgainst,
                                                            int i, int j)
{
    if (i == word.size())
        return std::vector<IMatch>{};
    else if (j == wordToMatchAgainst.size())
        return std::nullopt;

    if (word.at(i) == wordToMatchAgainst.at(j))
    {
        const std::optional<std::vector<IMatch>> result = _matchesSubString(word, wordToMatchAgainst, i + 1, j + 1);
        if (result)
            return join(IMatch{j, j + 1}, *result);
        return std::nullopt;
    }

    return _matchesSubString(word, wordToMatchAgainst, i, j + 1);
}

inline std::optional<std::vector<IMatch>> matchesSubString(const QString &word, const QString &wordToMatchAgainst)
{
    if (word.size() > wordToMatchAgainst.size())
        return std::nullopt;

    return _matchesSubString(word.toLower(), wordToMatchAgainst.toLower(), 0, 0);
}

// 对位 filters.ts:467 fuzzyContiguousFilter / :468 fuzzySeparateFilter。
inline const IFilter fuzzyContiguousFilter = orFilter({matchesPrefix, matchesCamelCase, matchesContiguousSubString});
inline const IFilter fuzzySeparateFilter = orFilter({matchesPrefix, matchesCamelCase, matchesSubString});

// 对位 filters.ts:469 fuzzyRegExpCache：有界缓存（基准 LRUCache(10000)）。
inline QCache<QString, QRegularExpression> &fuzzyRegExpCache()
{
    static QCache<QString, QRegularExpression> cache(10000);
    return cache;
}

// 对位 filters.ts:471 matchesFuzzy：先按通配模式整串正则命中，否则退回前缀/驼峰/子串筛选器。
inline std::optional<std::vector<IMatch>> matchesFuzzy(const QString &word, const QString &wordToMatchAgainst,
                                                       bool enableSeparateSubstringMatching = false)
{
    if (word.size() == 0)
        return emptyMatches;

    // 为通配模式构造并缓存正则
    QCache<QString, QRegularExpression> &cache = fuzzyRegExpCache();
    QRegularExpression *regexp = cache.object(word);
    if (!regexp)
    {
        regexp = new QRegularExpression(strings::convertSimple2RegExpPattern(word),
                                        QRegularExpression::CaseInsensitiveOption);
        cache.insert(word, regexp);
    }

    // 正则筛选
    const QRegularExpressionMatch match = regexp->match(wordToMatchAgainst);
    if (match.hasMatch())
        return std::vector<IMatch>{{static_cast<int>(match.capturedStart()), static_cast<int>(match.capturedEnd())}};

    // 默认筛选
    return enableSeparateSubstringMatching ? fuzzySeparateFilter(word, wordToMatchAgainst)
                                           : fuzzyContiguousFilter(word, wordToMatchAgainst);
}

} // namespace filters
} // namespace nextpilot::plotscope::foundation
