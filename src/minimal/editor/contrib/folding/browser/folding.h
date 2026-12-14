#pragma once

#include <QObject>

namespace nextpilot::plotscope::scintillaeditor {
class ScintillaEditorWidget;
}

namespace nextpilot::plotscope::editor {

// 折叠控制器：对位 VSCode `editor/contrib/folding/browser/folding.ts` 的 FoldingController
// （1.148.0 :4649，`registerEditorContribution(FoldingController.ID, ...)` :5822）。
//
// 载体差异：基准是自绘 canvas，折叠层级/区间/装饰全自管（foldingModel/foldingDecorations/
// hiddenRangeModel 等 13 文件）；本仓折叠层级由 Lexilla lexer 的 Fold() 经 Scintilla
// 自动计算，本控制器承载宿主侧的两件事实：
//   1. configure()：定义 7 个折叠 marker 槽位并强制全文着色（对位基准的 decoration 初始化）；
//   2. 折叠栏点击 → SCI_FOLDLINE toggle（对位基准折叠栏点击交互）。
// 命令面（foldAll/unfoldAll 等 EditorAction）尚未移植，登记于 docs/design/editor-qt-parity.md。
class FoldingController final : public QObject
{
    Q_OBJECT

public:
    explicit FoldingController(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);

    // 对位基准构造期 decoration 初始化：SETTEXT 之后定义折叠 marker 并强制着色计算层级。
    void configure();

    // 对位基准折叠栏点击切换折叠：点击任意折叠标记按所在行开合（SCI_FOLDLINE 而非
    // TOGGLEFOLD，marker 在父行）。line 为 0 基行号。
    void toggleOnMarginClick(int line0);

    // 折叠 marker 槽位与符号（对位基准 foldingDecorations 的 glyph 定义）：applyTheme
    // 按主题为这些槽位取色。两个数组等长（static_assert 在 cpp）。
    static const int *foldMarkers();
    static const int *foldSymbols();
    static int foldMarkerCount();

private:
    scintillaeditor::ScintillaEditorWidget *m_editor;
};

} // namespace nextpilot::plotscope::editor
