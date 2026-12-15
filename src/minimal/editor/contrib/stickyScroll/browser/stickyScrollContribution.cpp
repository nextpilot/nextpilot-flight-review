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
const bool kStickyScrollRegistered = []() noexcept {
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
