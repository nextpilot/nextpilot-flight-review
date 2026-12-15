#include "findController.h"

#include "base/common/lifecycle.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "platform/commands/common/commands.h"

#include <QApplication>
#include <QWidget>

#include <memory>

namespace nextpilot::plotscope::editor {

std::unique_ptr<nextpilot::plotscope::base::IDisposable> registerFindActions()
{
    using nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;

    // 两条命令的登记句柄收进 DisposableStore（对位基准 base/common/lifecycle.ts 的 DisposableStore）。
    auto store = std::make_unique<nextpilot::plotscope::base::DisposableStore>();

    // 对位 VSCode `actions.find`（findController.ts:61 / Ctrl+F）：显示查找浮层。
    store->add(nextpilot::plotscope::commands::commandsRegistry()
                   .registerCommand(
                       QStringLiteral("actions.find"),
                       [](const nextpilot::plotscope::instantiation::ServicesAccessor &, const QVariantMap &args) {
                           ScintillaEditorWidget *editor =
                               ScintillaEditorWidget::fromFocus(QApplication::focusWidget());
                           // 对位基准 findController.ts:573/1022 的 `!editor.hasModel()` 早退：
                           // 无模型（空编辑器）不显示查找浮层。基准的 readOnly 早退无 C++ 对位
                           // （ScintillaEditorWidget 无 readOnly 选项，属 C++/Qt 差异豁免）。
                           if (!editor || !editor->hasModel())
                               return QVariant(false);
                           editor->revealFind(args.value(QStringLiteral("replace")).toBool());
                           return QVariant(true);
                       })
                   .release());

    // 对位 VSCode `editor.action.startFindReplaceAction`（findController.ts:1004 / Ctrl+H）：
    // 独立命令（基准 FIND_IDS.StartFindReplaceAction），显示带替换行的查找浮层。
    // 键位在 workbench 默认表声明；这里只注册命令 handler，与 Ctrl+F 的两条命令并列。
    store->add(
        nextpilot::plotscope::commands::commandsRegistry()
            .registerCommand(QStringLiteral("editor.action.startFindReplaceAction"),
                             [](const nextpilot::plotscope::instantiation::ServicesAccessor &, const QVariantMap &) {
                                 ScintillaEditorWidget *editor =
                                     ScintillaEditorWidget::fromFocus(QApplication::focusWidget());
                                 // 对位基准 findController.ts:1022 的 `!editor.hasModel()` 早退（readOnly 无 C++ 对位）。
                                 if (!editor || !editor->hasModel())
                                     return QVariant(false);
                                 editor->revealFind(true);
                                 return QVariant(true);
                             })
            .release());

    return store;
}

} // namespace nextpilot::plotscope::editor
