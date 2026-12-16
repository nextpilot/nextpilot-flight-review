#pragma once

// suggestAlternatives.h —— 对位 VSCode
// `editor/contrib/suggest/browser/suggestAlternatives.ts`（1.148.0）。
//
// 基准出处：suggestAlternatives.ts :14 OtherSuggestions（RawContextKey
// 'hasOtherSuggestions'）、:15 SuggestAlternatives（:19 _model: CompletionModel、
// :21/:61 onDidChangeCursorPosition 复位监听、:23 _index、:25 _acceptNext、
// :27 _ignore）、:31 reset（全记账复位，_index 不动）、:36 set（无建议早退 +
// 备选定位 + 光标变更复位监听 :52-55）、:64 _moveIndex（fwd 循环移位，跳过带
// additionalTextEdits 的备选，轮数上限 = items.length）、:74/:77 next/prev →
// :81 _move（ignore 记账 + 移位 + acceptNext 回调）。
//
// 载体差异（登记）：
//   1. set/reset 的 context key 经 commands::contextKeyService() 全局服务承载
//      （基准 bindTo(IContextKeyService) 注入面 → 全局单例直取）。
//   2. _moveIndex 的 additionalTextEdits 过滤恒命中——同步 provider 契约
//      CompletionItem 无 additionalTextEdits 字段（languageProviders.h 登记）→
//      基准 :70-71 的 "无附加编辑即停" 条件恒真 → 首轮移位即停（循环结构仍按
//      基准逐行转译，含轮数上限与回环）。
//   3. ISelectedSuggestion（suggestWidget.ts :66，{index, item, model}）→ 本文件
//      同名结构承载：model 为持有副本指针（基准持 CompletionModel 引用同构）。
//   4. onDidChangeCursorPosition 复位监听经 ScintillaEditorWidget::
//      onDidChangeCursorPosition（ICodeEditor.onDidChangeCursorPosition 对位物）
//      直挂；_listener/.dispose 对位为 unique_ptr<base::IDisposable> 生命周期。

#include <functional>
#include <memory>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/contrib/suggest/browser/completionModel.h"
#include "editor/contrib/suggest/browser/suggest.h"
#include "platform/contextkey/common/contextkey.h"

namespace nextpilot::plotscope::editor {

// 对位 suggestWidget.ts :66 ISelectedSuggestion（{item, index, model}）。
struct ISelectedSuggestion
{
    CompletionItem item;
    int index;
    const CompletionModel *model;
};

// 对位 suggestAlternatives.ts :15 SuggestAlternatives。
class SuggestAlternatives final
{
public:
    // 对位 :14 static OtherSuggestions = RawContextKey('hasOtherSuggestions', false)
    // （C++ 承载：function-local static 引用访问面，规避静态初始化抛异常面，见 cpp）。
    static const commands::RawContextKey<bool> &OtherSuggestions();

    // 对位 :43 acceptNext: (selected: ISelectedSuggestion) => unknown。
    using AcceptNext = std::function<void(const ISelectedSuggestion &selected)>;

    // 对位 :54-59 构造（_editor 持有 + context key 绑定面）。
    explicit SuggestAlternatives(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :36 set：items 空 → 复位早退（:38-41）；无备选 → 复位早退（:43-48）；
    // 否则记账 model/index/回调、置位 context key 并挂光标复位监听（:50-56）。
    void set(const CompletionModel &model, int index, AcceptNext acceptNext);
    // 对位 :31 reset（_ckOtherSuggestions 复位 + _listener dispose + _model/
    // _acceptNext/_ignore 清账；_index 不动，基准 :35-41）。
    void reset();
    // 对位 :74 next / :77 prev。
    void next();
    void prev();
    // 对位 :14 'hasOtherSuggestions' context key 读取面（RawContextKey.getValue）。
    bool hasOtherSuggestions() const;

private:
    // 对位 :64-75 _moveIndex：循环移位（轮数上限 = items.length；命中"无附加
    // 编辑"项即停；整轮回环到原位也停；载体差异 2：同步契约下首轮即停）。
    static int moveIndex(bool fwd, const CompletionModel &model, int index);

    void move(bool fwd); // 对位 :81 _move。

    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr; // 对位 :22 _editor
    CompletionModel m_model;                                    // 对位 :19 _model: CompletionModel
    int m_index = 0;                                            // 对位 :23 _index
    bool m_ignore = false;                                      // 对位 :27 _ignore
    AcceptNext m_acceptNext;                                    // 对位 :25 _acceptNext
    std::unique_ptr<base::IDisposable> m_listener;              // 对位 :26 _listener（:21 复位监听）
};

} // namespace nextpilot::plotscope::editor
