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
//   2. highlight 位置面（FuzzyScore positions → 渲染高亮）不承载（呈现面 gap）。

#include <QList>

#include "editor/contrib/suggest/browser/suggest.h"

namespace nextpilot::plotscope::editor {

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

private:
    QList<CompletionItem> m_raw;
    QList<CompletionItem> m_filtered;
};

} // namespace nextpilot::plotscope::editor
