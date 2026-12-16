#pragma once

// suggestModel.h —— 对位 VSCode
// `editor/contrib/suggest/browser/suggestModel.ts`（1.148.0）。
//
// 基准出处：suggestModel.ts :40 State（Idle/Triggered/Manual/Auto）、:60 SuggestModel
// （ID 面、:120 trigger、:200 cancel、:240 selectNext/selectPrev/selectNextPage/
// selectPrevPage/selectFirst/selectLast/focus 面、wordContextKey 记账）、
// suggestOvertypingCapturer.ts / wordDistance.ts / suggestMemory.ts 同目录承载
// （overtyping 捕获、wordDistance 打分、memory 排序）。
//
// 载体差异（登记）：
//   1. State 状态机的自动触发（onDidType 触发字符）不承载——trigger/cancel 显式调用
//      承载（同 linkedEditing 差异 2 触发面收敛）；overtypingCapturer 经 capture/lock/
//      unlock 显式挂点承载（载体差异见 suggestOvertypingCapturer.h）。
//   2. wordDistance/suggestMemory 经可选服务指针接入（setMemory/setLocalityBonus），
//      未注入时走基准默认语义（score 排序）。
//   3. wordContextKey（ctxSuggestWidgetVisible 等 context key）→ 模型 bool 记账面。

#include <QString>

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "editor/contrib/suggest/browser/completionModel.h"
#include "editor/contrib/suggest/browser/suggest.h"
#include "editor/contrib/suggest/browser/suggestOvertypingCapturer.h"
#include "editor/contrib/suggest/browser/suggestMemory.h"
#include "editor/contrib/suggest/browser/wordDistance.h"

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
    // 对位 :128 _completionModel（trigger 时 set 后持有；重排面同步更新）。
    const CompletionModel &completionModel() const { return m_completionModel; }
    SuggestState state() const { return m_state; }

    // memory 服务（select 排序）+ localityBonus（wordDistance 开关）。
    void setMemory(SuggestMemoryService *memory) { m_memory = memory; }
    void setLocalityBonus(bool localityBonus) { m_localityBonus = localityBonus; }
    // overtypingCapturer 挂点（载体差异 1：显式调用承载）。
    OvertypingCapturer &overtypingCapturer() { return m_overtypingCapturer; }

    // 对位 suggestModel.ts onDidType 面：打字字符命中任一
    // provider 触发字符 → trigger(true)（quickSuggestions 自动触发语义）。
    bool onDidType(const QString &ch);

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    SuggestState m_state = SuggestState::Idle;
    bool m_visible = false;
    int m_selectedIndex = -1;
    CompletionItemModel m_items;
    CompletionModel m_completionModel; // 对位 :128 _completionModel
    SuggestMemoryService *m_memory = nullptr;
    bool m_localityBonus = false;
    OvertypingCapturer m_overtypingCapturer;
};

} // namespace nextpilot::plotscope::editor
