#include "toggleWordWrap.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "platform/commands/common/commands.h"

#include <QApplication>

namespace nextpilot::plotscope::workbench {

std::unique_ptr<nextpilot::plotscope::base::IDisposable> registerToggleWordWrapAction()
{
    using nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;

    // 对位 VSCode `editor.action.toggleWordWrap`（toggleWordWrap.ts:55）：
    // 作用于当前聚焦的 Scintilla 编辑器；handler 现取焦点，不捕获构造期对象。
    return nextpilot::plotscope::commands::commandsRegistry().registerCommand(
        QStringLiteral("editor.action.toggleWordWrap"),
        [](const nextpilot::plotscope::instantiation::ServicesAccessor &, const QVariantMap &) {
            ScintillaEditorWidget *editor = ScintillaEditorWidget::fromFocus(QApplication::focusWidget());
            return QVariant(editor ? editor->toggleWordWrap() : false);
        });
}

} // namespace nextpilot::plotscope::workbench
