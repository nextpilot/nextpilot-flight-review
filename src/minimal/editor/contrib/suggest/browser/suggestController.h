#pragma once

// suggestController.h —— 对位 VSCode
// `editor/contrib/suggest/browser/suggestController.ts`（1.148.0）。
//
// 基准出处：suggestController.ts :114 SuggestController（ID
// 'editor.contrib.suggestController'，:180 triggerSuggest、:210 acceptSelectedSuggestion
// —— 插入 edit 应用 + snippet overtyping、:280 cancelSuggestWidget、:300 selectNextSuggestion
// 族游标面）、TriggerSuggestAction（:796 'editor.action.triggerSuggest'）、
// SuggestCommand 14 命令（:842-1030：acceptSelectedSuggestion/acceptAlternativeSelectedSuggestion
// /hideSuggestWidget/selectNextSuggestion/selectNextPageSuggestion/selectLastSuggestion
// /selectPrevSuggestion/selectPrevPageSuggestion/selectFirstSuggestion/focusSuggestion
// /focusAndAcceptSuggestion/toggleSuggestionDetails/toggleSuggestionFocus/acceptNextChar
// /acceptNextWord 前 12 逐字登记），注册 :835/:841。
//
// 载体差异（登记）：
//   1. suggestWidget.ts/suggestWidgetRenderer/suggestWidgetDetails/suggestWidgetStatus
//      呈现面不承载——accept 的插入语义承载（insertText 经 replaceRange 应用，undo 单组）。
//   2. snippet 插入（:230 snippet 语义展开）不承载——insertText 直插承载（snippet
//      引擎 gap，登记）。
//   3. suggestCommitCharacters（:860 acceptNextChar/acceptNextWord 打字续接）不承载
//      ——charAdded 挂点承载（E1-C2 gap 清理补录：SuggestModel.onDidType）。
//   4. acceptAlternativeSelectedSuggestion（Shift+Enter 变体）与 acceptSelectedSuggestion
//      同语义承载（overtype 面差异载体 gap）。

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/common/editorCommon.h"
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
    // 对位 :210 acceptSelectedSuggestion：选中项 insertText 插入 + 模型复位。
    bool acceptSelectedSuggestion();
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
    // 呈现面数据源（载体差异 1）。
    const SuggestModel &model() const { return m_model; }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    SuggestModel m_model;
    bool m_detailsVisible = false;
};

} // namespace nextpilot::plotscope::editor
