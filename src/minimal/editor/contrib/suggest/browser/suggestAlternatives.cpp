#include "editor/contrib/suggest/browser/suggestAlternatives.h"

namespace nextpilot::plotscope::editor {

void SuggestAlternatives::set(const CompletionItemModel &model, int index, AcceptNext acceptNext)
{
    // 对位 :38-41：无建议 → 复位早退。
    if (model.items.isEmpty())
    {
        reset();
        return;
    }
    // 对位 :43-48：无备选（移位仍在原位）→ 复位早退。
    const int nextIndex = moveIndex(true, model.items, index);
    if (nextIndex == index)
    {
        reset();
        return;
    }
    // 对位 :50-55：记账 model/index/回调并置位（光标变更复位监听面载体差异 1）。
    m_model = model;
    m_index = index;
    m_acceptNext = std::move(acceptNext);
    m_ignore = false;
    m_active = true;
}

void SuggestAlternatives::reset()
{
    // 对位 :31-34 reset：全记账复位。
    m_active = false;
    m_model = CompletionItemModel();
    m_index = 0;
    m_acceptNext = nullptr;
    m_ignore = false;
}

void SuggestAlternatives::next()
{
    move(true); // 对位 :74 next → _move(true)。
}

void SuggestAlternatives::prev()
{
    move(false); // 对位 :77 prev → _move(false)。
}

int SuggestAlternatives::moveIndex(bool fwd, const QList<CompletionItem> &items, int index)
{
    // 对位 :66-73 _moveIndex：单步移位 + additionalTextEdits 过滤（移位后命中
    // "无附加编辑"项即停；全带附加编辑则回环到原位）。载体差异 3：同步契约
    // CompletionItem 无 additionalTextEdits 字段 → 过滤条件恒真 → 单步即停。
    const int n = items.size();
    if (n == 0)
        return index;
    const int newIndex = (index + n + (fwd ? +1 : -1)) % n;
    if (newIndex != index)
        return newIndex; // 对位 :70-71：!additionalTextEdits 恒真 → 单步 break。
    return index;        // 对位 :68-69：全为带附加编辑项 → 回环原位。
}

void SuggestAlternatives::move(bool fwd)
{
    // 对位 :81-95 _move：无 model → 无操作（:83-86）；ignore 记账内移位 + 回调
    // （事件面载体差异 4：直携 item）。
    if (m_model.items.isEmpty() || !m_acceptNext)
    {
        // nothing to reason about（对位 :83-86）
        return;
    }
    m_ignore = true;
    m_index = moveIndex(fwd, m_model.items, m_index);
    m_acceptNext(m_index, m_model.items.at(m_index));
    m_ignore = false;
}

} // namespace nextpilot::plotscope::editor
