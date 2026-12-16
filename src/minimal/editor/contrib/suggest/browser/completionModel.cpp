#include "editor/contrib/suggest/browser/completionModel.h"

#include "editor/common/fuzzyScorerLite.h"

namespace nextpilot::plotscope::editor {

void CompletionModel::set(const QList<CompletionItem> &raw, const QString &wordPrefix,
                          SnippetSortOrder snippetSortOrder)
{
    m_raw = raw;
    m_filtered.clear();
    m_highlights.clear();
    // 对位 completionModel.ts :100-200 _createCachedFilteredItems：word 前缀 + fuzzyScorer
    // 过滤 → 排序（snippetSortOrder + score 降序 + label 升序）。
    struct Scored
    {
        CompletionItem item;
        int score = 0;
        QString sortKey;
        QList<int> highlights; // 对位基准 FuzzyScore.positions（highlight 渲染消费）
    };
    QList<Scored> scored;
    for (const CompletionItem &item : raw)
    {
        // filterText 优先（基准 :110 item.filterText || item.label）。
        const QString text = item.filterText.isEmpty() ? item.label : item.filterText;
        // 前缀过滤（基准 :130 word.substring(leadingLineContent.length) 不匹配直接跳过）。
        if (!wordPrefix.isEmpty() && !text.startsWith(wordPrefix, Qt::CaseInsensitive))
        {
            const int fuzzy = fuzzyScoreLite(text, wordPrefix);
            if (fuzzy <= 0)
                continue;
            Scored s;
            s.item = item;
            s.score = fuzzy;
            s.sortKey = item.sortText.isEmpty() ? item.label : item.sortText;
            s.highlights = fuzzyScorePositions(text, wordPrefix); // 对位基准 positions 面
            scored.append(s);
            continue;
        }
        Scored s;
        s.item = item;
        s.score = 1'000'000; // 前缀全命中最高分（基准 :120 完整前缀匹配语义）
        s.sortKey = item.sortText.isEmpty() ? item.label : item.sortText;
        s.highlights = fuzzyScorePositions(text, wordPrefix);
        scored.append(s);
    }
    // 排序（基准 :150 compareItems：snippetSortOrder → score 降序 → sortText/label 升序）。
    std::sort(scored.begin(), scored.end(), [snippetSortOrder](const Scored &a, const Scored &b) {
        const bool aSnippet = a.item.kind == CompletionItemKind::Snippet;
        const bool bSnippet = b.item.kind == CompletionItemKind::Snippet;
        if (aSnippet != bSnippet)
        {
            // SnippetSortOrder：Top → snippet 在前；Bottom → 在后；Inline → 不动（score 面）。
            if (snippetSortOrder == SnippetSortOrder::Top)
                return aSnippet;
            if (snippetSortOrder == SnippetSortOrder::Bottom)
                return bSnippet;
        }
        if (a.score != b.score)
            return a.score > b.score;
        return a.sortKey < b.sortKey;
    });
    for (Scored &s : scored)
    {
        s.item.score = s.score; // 对位基准 CompletionItem.score 面填充（memory/inline 消费）
        m_filtered.append(s.item);
        m_highlights.append(s.highlights);
    }
}

} // namespace nextpilot::plotscope::editor
