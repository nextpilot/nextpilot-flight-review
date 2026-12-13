#pragma once

#include <QList>
#include <QString>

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
// 对位基准 `FuzzyScore = [score, number[] positions]`（fuzzyScorer.ts:16,155）：
// outPositions 非 null 时填入本次匹配的 target 下标（升序），与基准 positions.reverse() 后
// 的正序一致；不匹配时不写入（保持调用方传入值不变）。C++ 以输出参数承载基准二元组返回，
// 调用方只关心分数时可省略（默认 nullptr）。positions 是基准返回的一部分，按 1:1 提供。
int scoreFuzzy(const QString &target, const QString &query, const QString &queryLower, bool allowNonContiguousMatches,
               QList<int> *outPositions = nullptr);

} // namespace nextpilot::plotscope::base
