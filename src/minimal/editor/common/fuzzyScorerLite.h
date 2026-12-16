#pragma once

// fuzzyScorerLite.h —— 载体差异文件（非基准文件，登记 vscode-dir-baseline）：
// 基准 quickAccess/suggest 的候选打分走 base/common/fuzzyScorer.ts 的 scoreFuzzy；
// 本仓 base/common/fuzzyScorer.cpp 编译归属 ps_workbench_browser（L5），editor 层
// （L3）不可反向链接。本头以 editor 层内联函数承载同构语义：连续前缀命中最高分，
// 子序列跳字命中次之（对位 allowNonContiguousMatches=true 面），不匹配 -1
// （对位基准 NO_MATCH 哨兵）。等 base/common 编译归属下沉后切换回 scoreFuzzy。

#include <QList>
#include <QString>

namespace nextpilot::plotscope::editor {

inline int fuzzyScoreLite(const QString &target, const QString &query)
{
    if (query.isEmpty())
        return 1;
    const QString t = target.toLower();
    const QString q = query.toLower();
    if (t.startsWith(q))
        return 1'000'000; // 连续前缀命中（对位基准 startsWith 面的最高奖励）
    // 子序列跳字匹配（allowNonContiguousMatches 语义同构）。
    int ti = 0;
    int matches = 0;
    for (const QChar &qc : q)
    {
        const int found = t.indexOf(qc, ti);
        if (found < 0)
            return -1; // 不匹配（基准 NO_MATCH 哨兵语义）
        ti = found + 1;
        ++matches;
    }
    return matches * 100 - static_cast<int>(t.size() - q.size()); // 紧凑度奖励
}

// 带命中位置变体（对位基准 scoreFuzzy FuzzyScore.positions 输出面——completionModel
// highlight 渲染消费，E1-C2 gap 清理补录）。命中字符的下标序列（升序）。
inline QList<int> fuzzyScorePositions(const QString &target, const QString &query)
{
    QList<int> positions;
    if (query.isEmpty())
        return positions;
    const QString t = target.toLower();
    const QString q = query.toLower();
    if (t.startsWith(q))
    {
        for (int i = 0; i < q.size(); ++i)
            positions.append(i); // 连续前缀：0..q.size()-1
        return positions;
    }
    int ti = 0;
    for (const QChar &qc : q)
    {
        const int found = t.indexOf(qc, ti);
        if (found < 0)
            return {}; // 不匹配 → 空表（基准 NO_MATCH 语义）
        positions.append(found);
        ti = found + 1;
    }
    return positions;
}

} // namespace nextpilot::plotscope::editor
