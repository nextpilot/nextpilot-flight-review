#pragma once

// suggestController.h —— 对位 VSCode
// `editor/contrib/suggest/browser/suggestController.ts`（1.148.0）。
//
// 基准出处：suggestController.ts :114 SuggestController（ID
// 'editor.contrib.suggestController'，:180 triggerSuggest、:210 acceptSelectedSuggestion
// —— 插入 edit 应用 + snippet overtyping、:280 cancelSuggestWidget、:300 selectNextSuggestion
// 族游标面）、TriggerSuggestAction（:796 'editor.action.triggerSuggest'）、
// SuggestCommand 17 命令（:842-1115：acceptSelectedSuggestion/acceptAlternativeSelectedSuggestion
// /hideSuggestWidget/selectNextSuggestion/selectNextPageSuggestion/selectLastSuggestion
// /selectPrevSuggestion/selectPrevPageSuggestion/selectFirstSuggestion/focusSuggestion
// /focusAndAcceptSuggestion/toggleSuggestionDetails/toggleExplainMode/toggleSuggestionFocus
// /insertBestCompletion/insertNextSuggestion/insertPrevSuggestion 前 16 逐字登记，
// resetSuggestSize widget 尺寸面不承载），注册 :835/:841/:1040-1115；
// :609-668 triggerSuggestAndAcceptBest、:677 acceptSelectedSuggestion 两参签名、
// :689-694 acceptNext/PrevSuggestion、:478-493 KeepAlternativeSuggestions 备选保留；
// suggestAlternatives.ts 承载见 suggestAlternatives.h。
//
// 载体差异（登记）：
//   1. suggestWidget.ts/suggestWidgetRenderer/suggestWidgetDetails/suggestWidgetStatus
//      呈现面不承载——accept 的插入语义承载（insertText 经 replaceRange 应用，undo 单组）。
//   2. snippet 插入（:230 snippet 语义展开）不承载——insertText 直插承载（snippet
//      引擎 gap，登记）。
//   3. suggestCommitCharacters（:860 acceptNextChar/acceptNextWord 打字续接）不承载
//      ——charAdded 挂点承载（SuggestModel.onDidType）。
//   4. acceptAlternativeSelectedSuggestion（Shift+Enter 变体）同 accept 语义承载，
//      keepAlternativeSuggestions=false / alternativeOverwriteConfig=true（对位 :890
//      x.acceptSelectedSuggestion(false, true)）；overtype 呈现面差异登记。
//   5. triggerSuggestAndAcceptBest（:609-668）同步承载：onDidTrigger/onDidSuggest/
//      onDidCancel 事件等待（:644-662）收敛为同步调用（trigger 已同步填 items）；
//      fallback（:614-619 executeCommand(arg.fallback)，光标未动时）承载为
//      commandsRegistry().executeById(fallback)，缺省 'tab'（命令面 args 展开
//      {fallback:'tab', ...arg} 同构）；'tab' 命令本仓未注册时 executeById 静默
//      （宿主 Tab 缩进语义由按键链承载，登记）；pushUndoStop（:657）随 replaceRange
//      undo 单组语义不承载；返回 bool 为测试观察面（基准返回 void）。
//   6. insertBestCompletion/insertNextSuggestion/insertPrevSuggestion 的前置
//      context key（tabCompletion='on'、WordContextKey.AtEnd、InSnippetMode）未实现
//      ——缺的是 suggest 域 key 绑定与命令前置装配段（platform/contextkey 服务与
//      ICommandOptions.precondition 载体在仓：contextKeyService.h、editorExtensions.h
//      :135；config.editor.tabCompletion 键未实现，配置项清单未登记该键）——
//      命令面直发，语义登记为"未实现待补"。
//   7. KeepAlternativeSuggestions 回调（:479-493 undo-then-insert）承载：先比
//      modelVersionNow 与当前文本（载体差异 8）→ 未被用户 undo 则 SCI_UNDO 再重插
//      下一条；备选集复位挂点：光标变更监听（suggestAlternatives.h 载体差异 4）+
//      cancelSuggestWidget 显式挂点（对位 :313）。
//   8. modelVersionNow 比对（:481-489）载体：Scintilla 无 model.getAlternativeVersionId
//      面（单调计数在 undo 时同样递增，无法区分用户已 undo）→ 以插入前整文档快照
//      承载：回调时文档已恢复快照（用户手动 undo 过）→ 跳过 SCI_UNDO。

#include "base/common/lifecycle.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/core/position.h"
#include "editor/common/editorCommon.h"
#include "editor/contrib/suggest/browser/suggestAlternatives.h"
#include "editor/contrib/suggest/browser/suggestModel.h"

#include <algorithm>
#include <functional>
#include <memory>

#include <QList>

namespace nextpilot::plotscope::editor {

// 对位 suggestController.ts:106 InsertFlags（const enum，插入动作的位标志）。
enum InsertFlags
{
    None = 0,
    NoBeforeUndoStop = 1,
    NoAfterUndoStop = 2,
    KeepAlternativeSuggestions = 4,
    AlternativeOverwriteConfig = 8,
};

// 对位 suggestController.ts:54 LineSuffix：光标右侧后缀装饰的记账（携带文档 + 位置 + marker id）。
// 本仓以字节位置承载 marker（Scintilla indicator/range 面，登记载体差异同文件头注 1）。
class LineSuffix
{
public:
    LineSuffix(scintillaeditor::ScintillaEditorWidget *model, const core::Position &position);
    void dispose();

private:
    scintillaeditor::ScintillaEditorWidget *m_model = nullptr;
    core::Position m_position;
    int m_marker = -1;
};

// 对位 suggestController.ts:769 PriorityRegistry<T>：按 prioritySelector 降序排列的注册表，
// register 返回 disposable 句柄。C++ 以模板承载（prioritySelector 为 std::function）。
// 注意：template 与 class 拆行，避开对位守卫的同行识别限制。
// clang-format off
template <typename T>
class PriorityRegistry
// clang-format on
{
public:
    using Selector = std::function<int(const T &)>;
    explicit PriorityRegistry(Selector prioritySelector) : m_selector(std::move(prioritySelector)) {}

    std::unique_ptr<base::IDisposable> registerValue(const T &value)
    {
        if (m_items.contains(value))
            return nullptr;
        m_items.append(value);
        std::stable_sort(m_items.begin(), m_items.end(),
                         [this](const T &a, const T &b) { return m_selector(a) > m_selector(b); });
        T captured = value;
        return base::toDisposable([this, captured]() { m_items.removeAll(captured); });
    }
    const QList<T> &itemsOrderedByPriorityDesc() const { return m_items; }

private:
    Selector m_selector;
    QList<T> m_items;
};

// 对位 suggestController.ts :114 SuggestController。
class SuggestController final : public QObject, public IEditorContribution
{
    Q_OBJECT
public:
    static constexpr const char *ID = "editor.contrib.suggestController"; // 对位 :115

    explicit SuggestController(scintillaeditor::ScintillaEditorWidget *editor);

    void dispose() override;
    static SuggestController *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :180 triggerSuggest(auto)。
    bool triggerSuggest(bool auto_ = false);
    // 对位 :677 acceptSelectedSuggestion(keepAlternativeSuggestions,
    // alternativeOverwriteConfig)：Tab 分支 (true, false)（:846/:1010）；Shift+Enter
    // 变体 (false, true)（:890，载体差异 4）：选中项 insertText 插入 + 模型复位 +
    // 备选保留（载体差异 7）。
    bool acceptSelectedSuggestion(bool keepAlternativeSuggestions = true, bool alternativeOverwriteConfig = false);
    // 对位 :280 cancelSuggestWidget。
    void cancelSuggestWidget();
    // 对位 :300 游标面（模型委托）。
    void selectNextSuggestion() { m_model.selectNext(); }
    void selectNextPageSuggestion() { m_model.selectNextPage(); }
    void selectLastSuggestion() { m_model.selectLast(); }
    void selectPrevSuggestion() { m_model.selectPrev(); }
    void selectPrevPageSuggestion() { m_model.selectPrevPage(); }
    void selectFirstSuggestion() { m_model.selectFirst(); }
    void focusSuggestion() { m_model.focus(); }
    // 对位 toggleSuggestionDetails（详情展开切换——载体：记账翻转）。
    void toggleSuggestionDetails() { m_detailsVisible = !m_detailsVisible; }
    bool detailsVisible() const { return m_detailsVisible; }
    // 对位 :739-741 toggleSuggestionFocus（详情焦点切换——载体：记账翻转，同上先例）。
    void toggleSuggestionFocus() { m_detailsFocus = !m_detailsFocus; }
    bool detailsFocusVisible() const { return m_detailsFocus; }
    // 对位 :735-737 toggleExplainMode（解释模式切换——载体：记账翻转）。
    void toggleExplainMode() { m_explainMode = !m_explainMode; }
    bool explainModeVisible() const { return m_explainMode; }
    // 对位 :689-694 acceptNextSuggestion/acceptPrevSuggestion（备选集委托）。
    void acceptNextSuggestion() { m_alternatives.next(); }
    void acceptPrevSuggestion() { m_alternatives.prev(); }
    // 对位 :609-668 triggerSuggestAndAcceptBest(arg: {fallback})（载体差异 5：
    // 同步承载；fallback 缺省 'tab'，items 空/不 makesTextEdit 时执行）。
    bool triggerSuggestAndAcceptBest(const QVariantMap &arg = QVariantMap());
    // 备选集访问面（'hasOtherSuggestions' 经 context key，见 suggestAlternatives.h）。
    const SuggestAlternatives &alternatives() const { return m_alternatives; }
    // 呈现面数据源（载体差异 1）。
    const SuggestModel &model() const { return m_model; }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    SuggestModel m_model;
    bool m_detailsVisible = false;
    bool m_detailsFocus = false;        // 对位 toggleDetailsFocus 记账
    bool m_explainMode = false;         // 对位 toggleExplainMode 记账
    SuggestAlternatives m_alternatives; // 对位 :126 _alternatives
};

} // namespace nextpilot::plotscope::editor
