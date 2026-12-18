#include "editor/contrib/suggest/browser/suggestModel.h"

#include "editor/browser/editorBrowser.h"

#include <algorithm>

#include <memory>

namespace nextpilot::plotscope::editor {

using editor::ICodeEditor;

namespace {

// 光标所在词的字节边界（对位 ITextModel.getWordAtPosition；承载层用 SCI 分词语义）。
QPair<int, int> wordBytesAt(editor::ITextModel *model, int offset)
{
    const core::Position caret = model->getPositionAt(offset);
    const auto word = model->getWordAtPosition(caret);
    if (!word.has_value())
        return {offset, offset};
    return {model->getOffsetAt(core::Position(caret.lineNumber, word->startColumn)),
            model->getOffsetAt(core::Position(caret.lineNumber, word->endColumn))};
}

} // namespace

// ---- suggestModel.ts:65 LineContext ----

bool LineContext::shouldAutoTrigger(editor::ICodeEditor *editor)
{
    // 对位 :67-83：无模型 / 光标非词尾 / 纯数字词 → 不自动触发。
    if (!editor || !editor->hasModel())
        return false;
    const int line1 = editor->currentLine();
    const int column1 = editor->currentColumn();
    const int pos = editor->positionFromLineColumn(line1, column1);
    // 词边界经契约 getWordAtPosition（承载层 SCI 分词），字节换算走 getOffsetAt。
    const QPair<int, int> wordBytes = wordBytesAt(editor->getModel(), pos);
    const int wordStart = wordBytes.first;
    const int wordEnd = wordBytes.second;
    if (wordEnd != pos) // 光标须在词尾（:76）
        return false;
    if (wordStart == wordEnd)
        return false;
    const QByteArray word = editor->getModel()->getValue().toUtf8().mid(wordStart, (wordEnd) - (wordStart));
    bool numeric = !word.isEmpty();
    for (char c : word)
    {
        if (c < '0' || c > '9')
        {
            numeric = false;
            break;
        }
    }
    return !numeric; // :81 纯数字不触发
}

LineContext::LineContext(editor::ICodeEditor *editor, const core::Position &position,
                         const SuggestTriggerOptions &triggerOptions)
    : m_lineNumber(position.lineNumber), m_column(position.column), m_triggerOptions(triggerOptions)
{
    // 对位 :91-96：leadingLineContent = 行文本 [0, column-1)；leadingWord = 光标前词。
    if (editor && editor->hasModel())
    {
        // 行首字节位经契约 getOffsetAt(Position(1 基行,1)) 取得（清零 SCI_POSITIONFROMLINE）。
        const int lineStart = editor->getModel()->getOffsetAt(core::Position(m_lineNumber, 1));
        const int caret = editor->positionFromLineColumn(m_lineNumber, m_column);
        m_leadingLineContent =
            QString::fromUtf8(editor->getModel()->getValue().toUtf8().mid(lineStart, (caret) - (lineStart)));
        // 词边界经契约 getWordAtPosition（承载层 SCI 分词），字节换算走 getOffsetAt。
        const int wordStart = wordBytesAt(editor->getModel(), caret).first;
        m_leadingWord =
            QString::fromUtf8(editor->getModel()->getValue().toUtf8().mid(wordStart, (caret) - (wordStart)));
    }
}

SuggestModel::SuggestModel(editor::ICodeEditor *editor) : m_editor(editor) {}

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
    const int pos = m_editor->positionFromLineColumn(line1, column1);
    // 词边界经契约 getWordAtPosition（承载层 SCI 分词），字节换算走 getOffsetAt。
    const int wordStart = wordBytesAt(m_editor->getModel(), pos).first;
    QString prefix;
    if (wordStart < pos)
    {
        // 区间文本经 rangeText 助手（清零 SCI_SETTARGETRANGE / SCI_GETTARGETTEXT×2）。
        prefix = QString::fromUtf8(m_editor->getModel()->getValue().toUtf8().mid(wordStart, (pos) - (wordStart)));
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
    m_state = auto_ ? State::Auto : State::Manual;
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
    m_state = State::Idle;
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
