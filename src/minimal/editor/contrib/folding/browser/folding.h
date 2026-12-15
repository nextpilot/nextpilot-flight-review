#pragma once

#include <QObject>
#include <QList>

#include "editor/common/editorCommon.h"

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 折叠控制器：对位 VSCode `editor/contrib/folding/browser/folding.ts` 的 FoldingController
// （1.148.0 export class :68，ID :70 `editor.contrib.folding`，
// `registerEditorContribution(FoldingController.ID, ..., Eager)` :1241——eager because it
// uses saveViewState/restoreViewState）。
//
// 载体差异（登记）：基准是自绘 canvas，折叠层级/区间/装饰全自管（foldingModel/
// foldingDecorations/hiddenRangeModel 等 13 文件）；本仓折叠层级由 Lexilla lexer 的
// Fold() 经 Scintilla 自动计算，本控制器承载宿主侧对应面：
//   - onModelChanged()：模型/文本变化后的折叠状态重建（对位基准 onModelChanged :160）；
//   - onEditorMouseUp()：折叠栏点击开合（基准 toggle 发生于 onEditorMouseUp :382）；
//   - saveViewState/restoreViewState：视图状态存取（基准 :124/:140）；
//   - reveal：展开祖先折叠并定位（基准 :445）。
// 基准 getFoldingModel()（:228）不承载：折叠状态由 Scintilla 内核持有，本仓无独立
// FoldingModel 对象（登记差异）。命令面（foldAll/unfoldAll 等 EditorAction）尚未移植。
class FoldingController final : public QObject, public IEditorContribution
{
    Q_OBJECT

public:
    // 对位 `public static readonly ID = 'editor.contrib.folding'`（folding.ts:70，逐字）。
    // constexpr 字面量承载：QString 类静态会在跨 TU 静态初始化序上埋雷（fiasco），
    // 字面量零动态初始化，取值点用 QStringLiteral(ID)。
    static constexpr const char *ID = "editor.contrib.folding";
    // 对位 `public static get(editor)`（folding.ts:72）：按 id 取贡献实例。
    static FoldingController *get(scintillaeditor::ScintillaEditorWidget *editor);

    explicit FoldingController(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);
    void dispose() override;

    // 对位 onModelChanged（folding.ts:160，基准 private）：模型/文本变化后重建折叠状态。
    // 本仓 SETTEXT 会重置 Scintilla 折叠 marker，需显式重定义 7 个槽位并强制全文着色。
    void onModelChanged();

    // 对位 onEditorMouseUp（folding.ts:382，基准 private，toggle 发生于 mouseUp）：
    // 折叠栏点击开合。载体差异：Scintilla margin 点击为原子事件，基准 mouseDown/mouseUp
    // 两段式合并为单入口，命名取 mouseUp（toggle 语义所在）。line0 为 0 基行号。
    void onEditorMouseUp(int line0);

    // 对位 saveViewState（folding.ts:124）：当前收起的折叠父行（1 基，升序）。
    // Scintilla 承载：SCI_CONTRACTEDFOLDNEXT 遍历已收起折叠。
    QList<int> saveViewState() const;
    // 对位 restoreViewState（folding.ts:140）：按基线恢复收起状态。
    void restoreViewState(const QList<int> &contractedLines);
    // 对位 triggerFoldingModelChanged（folding.ts:238）：外部通知触发重算。
    void triggerFoldingModelChanged();
    // 对位 reveal（folding.ts:445）：展开该行所有祖先折叠并滚动到可见。
    // line1 为 1 基行号。
    void reveal(int line1);

    // 折叠 marker 槽位与符号（对位基准 foldingDecorations 的 glyph 定义）：applyTheme
    // 按主题为这些槽位取色。两个数组等长（static_assert 在 cpp）。
    static const int *foldMarkers();
    static const int *foldSymbols();
    static int foldMarkerCount();

private:
    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
};

} // namespace nextpilot::plotscope::editor
