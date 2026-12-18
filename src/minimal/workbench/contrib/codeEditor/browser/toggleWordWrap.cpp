#include "toggleWordWrap.h"

#include "editor/browser/editorExtensions.h"
#include "platform/commands/common/commands.h"

namespace nextpilot::plotscope::workbench {

std::unique_ptr<nextpilot::plotscope::base::IDisposable> registerToggleWordWrapAction()
{
    // 对位 VSCode `editor.action.toggleWordWrap`（toggleWordWrap.ts:55）：
    // 作用于当前聚焦编辑器，经 ICodeEditor 契约取用，不捕获具体编辑器实现。
    return nextpilot::plotscope::commands::commandsRegistry().registerCommand(
        QStringLiteral("editor.action.toggleWordWrap"),
        [](const nextpilot::plotscope::instantiation::ServicesAccessor &, const QVariantMap &) {
            editor::ICodeEditor *editor = editor::EditorCommand::resolveFocusedEditor();
            return QVariant(editor ? editor->toggleWordWrap() : false);
        });
}

} // namespace nextpilot::plotscope::workbench
