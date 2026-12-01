#include "FuzzyScore.h"

namespace nextpilot::plotscope::workbench {

namespace {

constexpr int kMatchBase = 1;
constexpr int kConsecutiveBonus = 8;
constexpr int kWordBoundaryBonus = 6;
constexpr int kCamelCaseBonus = 5;
constexpr int kFirstCharBonus = 10;
constexpr int kGapPenaltyPerChar = 1;
constexpr int kGapPenaltyCap = 6;

bool isBoundary(const QString &text, int index)
{
    if (index <= 0)
        return true;
    const QChar prev = text.at(index - 1);
    return !prev.isLetterOrNumber();
}

bool isCamelStart(const QString &text, int index)
{
    if (index <= 0)
        return false;
    return text.at(index).isUpper() && text.at(index - 1).isLower();
}

} // namespace

int scoreFuzzy(const QString &query, const QString &target)
{
    const QString q = query.trimmed();
    if (q.isEmpty())
        return 0;
    if (target.isEmpty())
        return -1; // 空 target 无法匹配非空 query，保持 -1 唯一哨兵

    const int qLen = q.size();
    const int tLen = target.size();

    // 大小写不敏感比较；用缩写的 Unicode 表示避免 toLower 改变字符数（如某些语言环境）。
    auto folded = [](QChar c) { return c.toLower(); };

    int score = 0;
    int qi = 0;
    int previousMatch = -2;
    for (int ti = 0; ti < tLen && qi < qLen; ++ti)
    {
        if (folded(target.at(ti)) != folded(q.at(qi)))
            continue;

        int bonus = kMatchBase;
        if (ti == previousMatch + 1)
            bonus += kConsecutiveBonus;
        if (isBoundary(target, ti))
            bonus += kWordBoundaryBonus;
        if (isCamelStart(target, ti))
            bonus += kCamelCaseBonus;
        if (qi == 0 && ti == 0)
            bonus += kFirstCharBonus;
        if (previousMatch >= 0 && ti > previousMatch + 1)
            bonus -= qMin((ti - previousMatch - 1) * kGapPenaltyPerChar, kGapPenaltyCap);

        // 每个命中至少贡献 kMatchBase：gap 惩罚只压低质量，不把有效匹配变成负分，
        // 保证 -1 是唯一的不匹配哨兵（调用方以 score<0 过滤）。
        score += qMax(bonus, kMatchBase);
        previousMatch = ti;
        ++qi;
    }

    if (qi < qLen)
        return -1; // 子序列都没走完 → 不匹配
    return score;
}

} // namespace nextpilot::plotscope::workbench
