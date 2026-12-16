#pragma once

// suggestAlternatives.h —— 对位 VSCode
// `editor/contrib/suggest/browser/suggestAlternatives.ts`（1.148.0）。
//
// 基准出处：suggestAlternatives.ts :15 SuggestAlternatives（OtherSuggestions
// context key → bool 记账面，载体差异 2）、:31 reset、:36 set（无备选早退 +
// 备选定位 + 光标变更复位监听面 :52-55）、:66 _moveIndex（跳过带
// additionalTextEdits 的备选）、:74/:77 next/prev → :81 _move（ignore 记账 +
// 移位 + acceptNext 回调）。
//
// 载体差异（登记）：
//   1. 光标变更复位监听（:52-55 _editor.onDidChangeCursorPosition）不承载——
//      reset 由 SuggestController 显式挂点承载（cancelSuggestWidget/插入回调面）。
//   2. RawContextKey 'hasOtherSuggestions' → bool 记账面 hasOtherSuggestions()
//      （同 suggestModel 差异 3 先例）。
//   3. _moveIndex 的 additionalTextEdits 过滤恒命中——同步 provider 契约
//      CompletionItem 无 additionalTextEdits 字段（languageProviders.h 登记）→
//      基准 :70-71 的 "无附加编辑即停" 条件恒真 → 单步移位即停。
//   4. ISelectedSuggestion 事件面 {index, item, model} → 回调参数
//      (nextIndex, nextItem) 承载（model 为持有副本，无需透传）。

#include <functional>

#include "editor/contrib/suggest/browser/suggest.h"

namespace nextpilot::plotscope::editor {

// 对位 suggestAlternatives.ts :15 SuggestAlternatives。
class SuggestAlternatives
{
public:
    // 对位 :36 set 的 acceptNext 回调（next→callback(nextIndex, nextItem)，事件面
    // {index, item, model} 载体差异 4：model 随持有副本承载 → 回调直携 item）。
    using AcceptNext = std::function<void(int nextIndex, const CompletionItem &nextItem)>;

    // 对位 :36 set：items 空 → 复位早退（:38-41）；无备选 → 复位早退（:43-48）；
    // 否则记账 model/index/回调并置位（:50-56）。
    void set(const CompletionItemModel &model, int index, AcceptNext acceptNext);
    // 对位 :31 reset。
    void reset();
    // 对位 :74 next / :77 prev。
    void next();
    void prev();
    // 载体差异 2：OtherSuggestions context key → bool 记账。
    bool hasOtherSuggestions() const { return m_active; }

private:
    // 对位 :66 _moveIndex：循环移位（同步契约无 additionalTextEdits → 不过滤，
    // 载体差异 3）。
    static int moveIndex(bool fwd, const QList<CompletionItem> &items, int index);

    void move(bool fwd); // 对位 :81 _move。

    bool m_active = false;       // 载体差异 2：OtherSuggestions 记账
    CompletionItemModel m_model; // 对位 :23 _model
    int m_index = 0;             // 对位 :24 _index
    bool m_ignore = false;       // 对位 :27 _ignore
    AcceptNext m_acceptNext;     // 对位 :25 _acceptNext
};

} // namespace nextpilot::plotscope::editor
