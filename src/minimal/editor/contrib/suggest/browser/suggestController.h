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
// :609-668 triggerSuggestAndAcceptBest、:689-694 acceptNext/PrevSuggestion、
// :478-493 KeepAlternativeSuggestions 备选保留；suggestAlternatives.ts 承载见
// suggestAlternatives.h。
//
// 载体差异（登记）：
//   1. suggestWidget.ts/suggestWidgetRenderer/suggestWidgetDetails/suggestWidgetStatus
//      呈现面不承载——accept 的插入语义承载（insertText 经 replaceRange 应用，undo 单组）。
//   2. snippet 插入（:230 snippet 语义展开）不承载——insertText 直插承载（snippet
//      引擎 gap，登记）。
//   3. suggestCommitCharacters（:860 acceptNextChar/acceptNextWord 打字续接）不承载
//      ——charAdded 挂点承载（SuggestModel.onDidType）。
//   4. acceptAlternativeSelectedSuggestion（Shift+Enter 变体）同 accept 语义承载，
//      keepAlternatives=false（对位 :681 flags 分支，overtype 面差异载体 gap）。
//   5. triggerSuggestAndAcceptBest（:609-668）同步承载：onDidTrigger/onDidSuggest/
//      onDidCancel 事件等待（:644-662）收敛为同步调用（trigger 已同步填 items）；
//      fallback（:614-619 executeCommand('tab')）不承载——本仓无 commandService 面，
//      Tab 原生缩进语义由宿主按键链承载，返回 false 表未接受（登记 gap）；
//      pushUndoStop（:657）随 replaceRange undo 单组语义不承载。
//   6. insertBestCompletion/insertNextSuggestion/insertPrevSuggestion 的前置
//      context key（tabCompletion='on'、WordContextKey.AtEnd、InSnippetMode）
//      不承载——命令面直发（contextkey 系统载体 gap，同 suggestModel 差异 3）。
//   7. KeepAlternativeSuggestions 回调（:479-493 undo-then-insert 循环）承载为
//      SCI_UNDO + 重插入（单组 undo 语义同构）；备选集复位挂点由 cancelSuggestWidget
//      显式承载（对位 :313，光标监听面载体差异 1 见 suggestAlternatives.h）。

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/editorCommon.h"
#include "editor/contrib/suggest/browser/suggestAlternatives.h"
#include "editor/contrib/suggest/browser/suggestModel.h"

namespace nextpilot::plotscope::editor {

// 对位 suggestController.ts :114 SuggestController。
class SuggestController final : public QObject, public IEditorContribution
{
    Q_OBJECT
public:
public:
    static constexpr const char *ID = "editor.contrib.suggestController"; // 对位 :115

    explicit SuggestController(scintillaeditor::ScintillaEditorWidget *editor);

    void dispose() override;
    static SuggestController *get(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :180 triggerSuggest(auto)。
    bool triggerSuggest(bool auto_ = false);
    // 对位 :210-260 acceptSelectedSuggestion（:675-681 签名：Tab 分支
    // keepAlternativeSuggestions=true；Shift+Enter 变体 false，载体差异 4）：
    // 选中项 insertText 插入 + 模型复位 + 备选保留（载体差异 7）。
    bool acceptSelectedSuggestion(bool keepAlternatives = true);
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
    // 对位 :609-668 triggerSuggestAndAcceptBest（载体差异 5：同步承载，fallback
    // 不承载 → items 空/不 makesTextEdit 返回 false）。
    bool triggerSuggestAndAcceptBest();
    // 备选集（载体差异 7）访问面。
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
