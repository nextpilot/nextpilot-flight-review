#pragma once

// completionModel.h —— 对位 VSCode
// `editor/contrib/suggest/browser/completionModel.ts`（1.148.0）。
//
// 基准出处：completionModel.ts :50 CompletionModel（:70 set(raw) → :100 _createCachedFilteredItems
// —— word 前缀 + fuzzyScorer 过滤、:150 compareItems 排序（snippetSortOrder + score +
// label 升序）、:230 filtered items 面、stats 记账）。
//
// 载体差异（登记）：
//   1. kind 配置权重（editor.suggest.filter/sort 配置面）不承载——基准默认语义
//      （score 降序 + label 升序 + snippetSortOrder）承载。

#include <QList>
#include <QString>

#include <utility>

#include "editor/contrib/suggest/browser/suggest.h"

namespace nextpilot::plotscope::editor {

// 对位 completionModel.ts:15 `type StrictCompletionItem = Required<CompletionItem>`：
// 所有字段必填的 completion 项（C++ 承载为 CompletionItem 同义，字段已全必填）。
using StrictCompletionItem = CompletionItem;

// 对位 completionModel.ts:17 ICompletionStats：标签长度统计（补全项过滤记账）。
struct ICompletionStats
{
    int pLabelLen = 0;
};

// 对位 completionModel.ts:28 Refilter（const enum，重新过滤范围）。
enum class Refilter
{
    Nothing = 0,
    All = 1,
    Incr = 2,
};

// 对位 completionModel.ts:21 LineContext：补全模型的行上下文（前导行内容 + 字符数增量）。
// 与 suggestModel::LineContext 同名但语义不同（那是自动触发词上下文）——按用户铁律
// 「重名换 namespace」，本类落 completionmodel namespace。
namespace completionmodel {

class LineContext
{
public:
    LineContext(QString leadingLineContent, int characterCountDelta)
        : leadingLineContent(std::move(leadingLineContent)), characterCountDelta(characterCountDelta)
    {
    }
    QString leadingLineContent;
    int characterCountDelta = 0;
};

} // namespace completionmodel

// 对位 completionModel.ts :50 CompletionModel。
class CompletionModel
{
public:
    // 对位 :70 set(raw, leadingLineContent)：raw 收集 + 过滤列建立。
    void set(const QList<CompletionItem> &raw, const QString &wordPrefix, SnippetSortOrder snippetSortOrder);

    // 对位 :230 get items（过滤 + 排序后列表）。
    const QList<CompletionItem> &items() const { return m_filtered; }

    // 对位 stats 面（载体差异：filtered/topPinned 计数简版）。
    int filteredCount() const { return m_filtered.size(); }
    int rawCount() const { return m_raw.size(); }

    // highlight 位置面（对位基准 FuzzyScore.positions → 渲染高亮；与 items() 平行）。
    // highlightPositions(i) 返回第 i 个过滤项 label 的命中下标序列（升序）。
    QList<int> highlightPositions(int index) const
    {
        return (index >= 0 && index < m_highlights.size()) ? m_highlights[index] : QList<int>();
    }

private:
    QList<CompletionItem> m_raw;
    QList<CompletionItem> m_filtered;
    QList<QList<int>> m_highlights;
};

} // namespace nextpilot::plotscope::editor
