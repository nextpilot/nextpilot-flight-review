#include "editor/contrib/suggest/browser/suggestAlternatives.h"

#include "editor/browser/editorBrowser.h"

#include "platform/contextkey/browser/contextKeyService.h"

namespace nextpilot::plotscope::editor {

using editor::ICodeEditor;

// 对位 suggestAlternatives.ts :14 static OtherSuggestions =
// new RawContextKey<boolean>('hasOtherSuggestions', false)。C++ 承载：function-local
// static（首次访问构造，规避 bugprone-throwing-static-initialization——静态初始化
// 面不可抛，修法对位 files.contribution.cpp 的 noexcept 先例）。
const commands::RawContextKey<bool> &SuggestAlternatives::OtherSuggestions()
{
    static const commands::RawContextKey<bool> kOtherSuggestions{QStringLiteral("hasOtherSuggestions"), false};
    return kOtherSuggestions;
}

SuggestAlternatives::SuggestAlternatives(editor::ICodeEditor *editor) : m_editor(editor)
{
    // 对位 :54-59：_editor 持有 + _ckOtherSuggestions.bindTo(contextKeyService)
    // （载体差异 1：全局服务直取，bindTo 面不承载）。
}

void SuggestAlternatives::set(const CompletionModel &model, int index, AcceptNext acceptNext)
{
    // 对位 :38-41：无建议 → 复位早退。
    if (model.items().isEmpty())
    {
        reset();
        return;
    }
    // 对位 :43-48：无备选（移位仍在原位）→ 复位早退。
    const int nextIndex = moveIndex(true, model, index);
    if (nextIndex == index)
    {
        reset();
        return;
    }
    // 对位 :50-55：记账 model/index/回调、置位 context key 并挂光标变更复位
    // 监听（!_ignore 时 reset）。
    m_model = model;
    m_index = index;
    m_acceptNext = std::move(acceptNext);
    m_ignore = false;
    OtherSuggestions().setValue(commands::contextKeyService(), true);
    if (m_editor)
    {
        m_listener = m_editor->onDidChangeCursorPosition([this](const ICursorPositionChangedEvent &) {
            // 对位 :52-55：if (!this._ignore) { this.reset(); }
            if (!m_ignore)
                reset();
        });
    }
}

void SuggestAlternatives::reset()
{
    // 对位 :31-34 reset：context key 复位 + 监听 dispose + _model/_acceptNext/
    // _ignore 清账（_index 不动——基准 :35-41 未触碰 _index）。
    OtherSuggestions().reset(commands::contextKeyService());
    // 撤销动作在 dispose() 里，unique_ptr 析构只 delete 不退订；editor 长寿命，
    // 误留捕获裸 this 的 listener 会 UAF。
    if (m_listener)
        m_listener->dispose();
    m_listener.reset();
    m_model = CompletionModel();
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

bool SuggestAlternatives::hasOtherSuggestions() const
{
    // 对位 :14 'hasOtherSuggestions' RawContextKey.getValue（载体差异 1）。
    return OtherSuggestions().getValue(commands::contextKeyService());
}

int SuggestAlternatives::moveIndex(bool fwd, const CompletionModel &model, int index)
{
    // 对位 :64-75 _moveIndex：newIndex 循环移位，轮数上限 = items.length；
    // 命中"无附加编辑"项即停；整轮回环到 index 也停。载体差异 2：同步契约
    // CompletionItem 无 additionalTextEdits 字段 → 基准 :70-71 过滤条件
    // （!additionalTextEdits）恒真 → 首轮移位即停（循环结构逐行保留）。
    int newIndex = index;
    for (int rounds = model.items().size(); rounds > 0; rounds--)
    {
        const int n = model.items().size();
        if (n == 0)
            break;
        newIndex = (newIndex + n + (fwd ? +1 : -1)) % n;
        if (newIndex == index)
            break; // 对位 :67-69：整轮回环到原位。
        // 对位 :70-71：if (!items[newIndex].completion.additionalTextEdits) break
        // ——同步契约无该字段，过滤恒真 → 首轮即停（载体差异 2）。
        break;
    }
    return newIndex;
}

void SuggestAlternatives::move(bool fwd)
{
    // 对位 :81-97 _move：无 model → 无操作（:83-86）；ignore 记账内移位 +
    // acceptNext 回调（载荷 ISelectedSuggestion {index, item, model}，载体差异 3）。
    if (m_model.items().isEmpty() || !m_acceptNext)
    {
        // nothing to reason about（对位 :83-86）
        return;
    }
    m_ignore = true;
    m_index = moveIndex(fwd, m_model, m_index);
    m_acceptNext(ISelectedSuggestion{m_model.items().at(m_index), m_index, &m_model});
    m_ignore = false;
}

} // namespace nextpilot::plotscope::editor
