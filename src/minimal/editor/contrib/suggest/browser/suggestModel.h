#pragma once

// suggestModel.h —— 对位 VSCode
// `editor/contrib/suggest/browser/suggestModel.ts`（1.148.0）。
//
// 基准出处：suggestModel.ts :40 State（Idle/Triggered/Manual/Auto）、:60 SuggestModel
// （ID 面、:120 trigger、:200 cancel、:240 selectNext/selectPrev/selectNextPage/
// selectPrevPage/selectFirst/selectLast/focus 面、wordContextKey 记账）、
// suggestOvertypingCapturer.ts / wordDistance.ts（打字捕获/词距排序——登记 gap）。
//
// 载体差异（登记）：
//   1. State 状态机的自动触发（onDidType 触发字符/打字捕获 overtypingCapturer）不承载
//      ——trigger/cancel 显式调用承载（同 linkedEditing 差异 2 触发面收敛）。
//   2. wordDistance.ts（词距打分）与 suggestMemory.ts（记忆排序）不承载——登记 gap
//      （基准默认语义为 score 排序，completionModel 已承载）。
//   3. wordContextKey（ctxSuggestWidgetVisible 等 context key）→ 模型 bool 记账面。

#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/contrib/suggest/browser/completionModel.h"
#include "editor/contrib/suggest/browser/suggest.h"

namespace nextpilot::plotscope::editor {

// 对位 suggestModel.ts :40 State。
enum class SuggestState
{
    Idle,
    Triggered,
    Manual,
    Auto,
};

// 对位 :60 SuggestModel。
class SuggestModel
{
public:
    explicit SuggestModel(scintillaeditor::ScintillaEditorWidget *editor);

    // 对位 :120 trigger(auto)：provider 收集 → completionModel.set → state 记账。
    bool trigger(bool auto_ = false, const CompletionOptions &options = CompletionOptions());
    // 对位 :200 cancel：清模型 + state 复位。
    void cancel();
    // 选中面（载体差异 1：无 widget，选中游标记账承载）。
    int selectedIndex() const { return m_selectedIndex; }
    void selectNext();
    void selectPrev();
    void selectNextPage(int pageSize = 10);
    void selectPrevPage(int pageSize = 10);
    void selectFirst();
    void selectLast();
    void focus(); // 对位 :260 focus（选中 ↔ 未选中切换面，载体：游标归零）
    // 载体差异 3：context key 记账读取面。
    bool isSuggestWidgetVisible() const { return m_visible; }
    bool hasFocusedSuggestion() const { return m_visible && !m_items.items.isEmpty(); }
    // 呈现面数据源（载体差异 1）。
    const CompletionItemModel &items() const { return m_items; }
    SuggestState state() const { return m_state; }

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    SuggestState m_state = SuggestState::Idle;
    bool m_visible = false;
    int m_selectedIndex = -1;
    CompletionItemModel m_items;
};

} // namespace nextpilot::plotscope::editor
