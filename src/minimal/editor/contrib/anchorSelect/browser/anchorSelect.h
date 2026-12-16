#pragma once

// anchorSelect.h —— 对位 VSCode `editor/contrib/anchorSelect/browser/anchorSelect.ts`
// （1.148.0，219 行）：选区锚点（Selection Anchor）控制器与四动作。
//
// 基准出处：SelectionAnchorSet RawContextKey（:24）、SelectionAnchorController（:26-98，
// ID 'editor.contrib.selectionAnchorController' :28，Lazy 注册 :215）、
// SetSelectionAnchor（:100 Ctrl+K Ctrl+B）/GoToSelectionAnchor（:113）/
// SelectFromAnchorToCursor（:125 Ctrl+K Ctrl+K）/CancelSelectionAnchor（:138 Escape），
// 注册面 :212-218。
//
// 载体差异（登记）：
//   1. 基准锚点经 decoration（TrackedRangeStickiness.NeverGrowsWhenTypingAtEdges，:47-53）
//      跨编辑跟随；本仓 Scintilla 无 tracked range 承载，以锚点字节位静态存储（编辑不跟随，
//      登记 gap；anchorSelect.css 的 selection-anchor 类样式不承载）。
//   2. 基准 SelectionAnchorSet ContextKey（绑定 IContextKeyService，:35）→ 控制器成员
//      bool 承载（本仓无 contextkey 面，动作经 run 内判空早退对位 precondition）。
//   3. onDidChangeModel 重置（:41）→ 不监听：模型切换由宿主持有 widget 生命周期承载（登记）。
//   4. alert() aria 播报（:57/:67/:87）→ 宿主无障碍层另行承载（登记，同 wordOperations 头注 3）。
//   5. MarkdownString hoverMessage（:50）不承载（本仓 decoration 无 hover 消息通道）。
//   6. 锚点可视标记 → indicator 槽 11（INDIC_FULLBOX，登记差异：基准为 css className 装饰）。

#include <QObject>

#include "editor/browser/editorExtensions.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {

// 对位 SelectionAnchorController（anchorSelect.ts:26）。
class SelectionAnchorController final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.selectionAnchorController";          // 对位 :28
    static SelectionAnchorController *get(scintillaeditor::ScintillaEditorWidget *editor); // 对位 :30

    explicit SelectionAnchorController(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);

    void dispose() override;

    void setSelectionAnchor();                               // 对位 :44
    void goToSelectionAnchor();                              // 对位 :66
    void selectFromAnchorToCursor();                         // 对位 :75
    void cancelSelectionAnchor();                            // 对位 :86
    bool isAnchorSet() const { return m_anchorOffset >= 0; } // 载体差异 2：SelectionAnchorSet 承载

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    int m_anchorOffset = -1; // 载体差异 1：decoration id → 锚点字节位（-1 = 未设置）
};

} // namespace nextpilot::plotscope::editor
