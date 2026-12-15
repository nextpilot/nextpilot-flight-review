// 对位 VSCode `src/vs/workbench/contrib/debug/browser/debug.contribution.ts`
// （1.148.0）的贡献注册面。基准 :110-112 注册三个编辑器贡献：
//   - 'editor.contrib.callStack'（CallStackEditorContribution）  → 未立项，不注册空壳
//   - BREAKPOINT_EDITOR_CONTRIBUTION_ID（BreakpointEditorContribution）→ 本文件承载（:111）
//   - EDITOR_CONTRIBUTION_ID（DebugEditorContribution）           → 未立项，不注册空壳
// C++ 静态初始化器承载注册时点（语言差异见 editorExtensions.h）。

#include "editor/browser/editorExtensions.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "workbench/contrib/debug/browser/breakpointEditorContribution.h"
#include "workbench/contrib/debug/common/debugModel.h"

namespace nextpilot::plotscope::workbench {
namespace {
// NOLINTNEXTLINE(bugprone-throwing-static-initialization)：TS 侧为模块顶层注册
// （import 副作用），C++ 侧以静态初始化器承载（载体差异，见 editorExtensions.h）；
// 工厂 lambda 中的 new 不在静态初始化期执行，分配失败由实例化时正常传播。
const bool kBreakpointContributionRegistered = [] {
    editor::registerEditorContribution(
        QString::fromUtf8(BREAKPOINT_EDITOR_CONTRIBUTION_ID),
        [](scintillaeditor::ScintillaEditorWidget *editor) { return new BreakpointEditorContribution(editor, editor); },
        editor::EditorContributionInstantiation::AfterFirstRender);
    return true;
}();
} // namespace
} // namespace nextpilot::plotscope::workbench
