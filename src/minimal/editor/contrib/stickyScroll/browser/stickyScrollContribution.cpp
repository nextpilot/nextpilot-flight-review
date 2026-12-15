// 对位 VSCode `src/vs/editor/contrib/stickyScroll/browser/stickyScrollContribution.ts`
// （1.148.0）——基准该文件只含贡献注册（:11）：
//   registerEditorContribution(StickyScrollController.ID, StickyScrollController,
//                              EditorContributionInstantiation.AfterFirstRender);
// C++ 静态初始化器承载注册时点（语言差异见 editorExtensions.h）。

#include "editor/browser/editorExtensions.h"
#include "editor/contrib/stickyScroll/browser/stickyScrollController.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {
namespace {
// NOLINTNEXTLINE(bugprone-throwing-static-initialization)：TS 侧为模块顶层注册
// （import 副作用），C++ 侧以静态初始化器承载（载体差异，见 editorExtensions.h）；
// 工厂 lambda 中的 new 不在静态初始化期执行，分配失败由实例化时正常传播。
const bool kStickyScrollRegistered = [] {
    registerEditorContribution(
        StickyScrollController::ID,
        [](scintillaeditor::ScintillaEditorWidget *editor) {
            return new StickyScrollController(editor, nullptr, editor->outlineModelService(), editor);
        },
        EditorContributionInstantiation::AfterFirstRender);
    return true;
}();
} // namespace
} // namespace nextpilot::plotscope::editor
