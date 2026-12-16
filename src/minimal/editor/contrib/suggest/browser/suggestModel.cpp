#include "editor/contrib/suggest/browser/suggestModel.h"

#include "Scintilla.h"

#include <algorithm>

#include <memory>

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

SuggestModel::SuggestModel(ScintillaEditorWidget *editor) : m_editor(editor) {}

bool SuggestModel::trigger(bool auto_, const CompletionOptions &options)
{
    // 对位 suggestModel.ts :120-200 trigger：provider 收集 → completionModel.set →
    // state 记账（Manual/Auto）；无结果 → cancel（基准 :170 无建议路径）。
    if (!m_editor || !m_editor->hasModel())
        return false;
    const int line1 = m_editor->currentLine();
    const int column1 = m_editor->currentColumn();
    CompletionItemModel items;
    if (!provideSuggestionItems(m_editor, line1, column1, options, items))
    {
        cancel();
        return false;
    }
    // word 前缀（completionModel.set 的 leadingLineContent 面——光标词形）。
    const long pos = m_editor->positionFromLineColumn(line1, column1);
    const long wordStart = m_editor->send(SCI_WORDSTARTPOSITION, pos, true);
    QString prefix;
    if (wordStart < pos)
    {
        m_editor->send(SCI_SETTARGETRANGE, wordStart, pos);
        const sptr_t len = m_editor->send(SCI_GETTARGETTEXT);
        QByteArray text(static_cast<int>(len) + 1, '\0');
        m_editor->send(SCI_GETTARGETTEXT, 0, reinterpret_cast<sptr_t>(text.data()));
        text.truncate(static_cast<int>(len));
        prefix = QString::fromUtf8(text);
    }
    CompletionModel model;
    model.set(items.items, prefix, options.snippetSortOrder);
    m_completionModel = model; // 对位 :128 _completionModel = new CompletionModel(...)。
    // 对位 suggestModel.ts _suggestMemoryService/WordDistance 面：
    // memory select 决定初始选中项；localityBonus 开 → wordDistance 重排。
    if (m_memory)
    {
        m_selectedIndex =
            m_memory->select(m_editor->languageId(), core::Position{line1, column1 + static_cast<int>(prefix.size())},
                             QString(), model.items());
    }
    if (m_localityBonus)
    {
        std::unique_ptr<WordDistance> distance =
            createWordDistance(m_editor, core::Position{line1, column1}, m_localityBonus);
        if (distance)
        {
            // 对位 completionModel _createCachedFilteredItems 的 distance 消费面：以
            // 词距微调排序（distance 小者靠前，同分保持 score 序）。
            const QList<CompletionItem> filtered = model.items();
            struct Weighted
            {
                CompletionItem item;
                int dist = 0;
            };
            QList<Weighted> weighted;
            for (const CompletionItem &item : filtered)
                weighted.append(Weighted{item, distance->distance(core::Position{line1, column1}, item)});
            std::stable_sort(weighted.begin(), weighted.end(),
                             [](const Weighted &a, const Weighted &b) { return a.dist < b.dist; });
            CompletionItemModel reweighted = items;
            reweighted.items.clear();
            for (const Weighted &w : weighted)
                reweighted.items.append(w.item);
            m_items = reweighted;
            CompletionModel reweightedModel;
            reweightedModel.set(reweighted.items, prefix, options.snippetSortOrder);
            m_completionModel = reweightedModel; // 重排面同步更新（对位 _completionModel）。
            return true;
        }
    }
    m_items = items;
    m_visible = true;
    m_state = auto_ ? SuggestState::Auto : SuggestState::Manual;
    m_selectedIndex = -1;
    return true;
}

bool SuggestModel::onDidType(const QString &ch)
{
    // 对位 suggestModel.ts :100-118 onDidType：字符命中 provider 触发字符 → auto 触发。
    if (!m_editor || !m_editor->hasModel())
        return false;
    bool hasTrigger = false;
    for (CompletionItemProvider *provider : completionItemProviderRegistry().allFor(m_editor->languageId()))
    {
        if (provider->triggerCharacters().contains(ch))
        {
            hasTrigger = true;
            break;
        }
    }
    if (!hasTrigger)
        return false;
    CompletionOptions options;
    options.triggerKind = CompletionTriggerKind::TriggerCharacter;
    options.triggerCharacter = ch;
    return trigger(true, options);
}

void SuggestModel::cancel()
{
    // 对位 :200-230 cancel：清模型 + 记账复位。
    m_items = CompletionItemModel();
    m_visible = false;
    m_state = SuggestState::Idle;
    m_selectedIndex = -1;
}

void SuggestModel::selectNext()
{
    // 对位 :240 selectNext（游标 +1，不 wrap——基准 focusFirst/Last 面：末条停驻）。
    const int max = static_cast<int>(m_items.items.size()) - 1;
    if (m_selectedIndex < max)
        ++m_selectedIndex;
}

void SuggestModel::selectPrev()
{
    // 对位 :250 selectPrev（游标 -1，-1 停驻）。
    if (m_selectedIndex > -1)
        --m_selectedIndex;
}

void SuggestModel::selectNextPage(int pageSize)
{
    // 对位 :260 selectNextPage（步长页，末条收敛）。
    const int max = static_cast<int>(m_items.items.size()) - 1;
    m_selectedIndex = qMin(m_selectedIndex + pageSize, max);
}

void SuggestModel::selectPrevPage(int pageSize)
{
    // 对位 :270 selectPrevPage。
    m_selectedIndex = qMax(m_selectedIndex - pageSize, -1);
}

void SuggestModel::selectFirst()
{
    // 对位 :280 selectFirst。
    m_selectedIndex = m_items.items.isEmpty() ? -1 : 0;
}

void SuggestModel::selectLast()
{
    // 对位 :290 selectLast。
    m_selectedIndex = static_cast<int>(m_items.items.size()) - 1;
}

void SuggestModel::focus()
{
    // 对位 :300 focus：未选中 → 首条；已选中 → 归零（未选中态）。
    if (m_selectedIndex == -1)
        selectFirst();
    else
        m_selectedIndex = -1;
}

} // namespace nextpilot::plotscope::editor
