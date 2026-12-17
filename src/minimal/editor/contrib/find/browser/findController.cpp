#include "findController.h"

#include "findModel.h" // FIND_IDS（findModel.ts:60，命令 id 基准 home）

#include "base/common/lifecycle.h"
#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "platform/commands/common/commands.h"

#include <QApplication>
#include <QHash>
#include <QWidget>

#include <memory>

namespace nextpilot::plotscope::editor {

using nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;

// ---- findController.ts:95 / :462 查找控制器 ----

CommonFindController *CommonFindController::get(ScintillaEditorWidget *editor)
{
    // 对位 :get(editor)：按编辑器取控制器实例（本仓函数级静态映射，单进程语义）。
    static QHash<ScintillaEditorWidget *, CommonFindController *> registry;
    if (!editor)
        return nullptr;
    auto it = registry.find(editor);
    if (it != registry.end())
        return it.value();
    auto *controller = new FindController(editor);
    registry.insert(editor, controller);
    return controller;
}

CommonFindController::CommonFindController(ScintillaEditorWidget *editor) : m_editor(editor) {}
CommonFindController::~CommonFindController() = default;

void CommonFindController::start(const IFindStartOptions &opts)
{
    // 对位 :_start：启动查找浮层（forceRevealReplace → 显示替换行；shouldFocus → 焦点去向）。
    if (!m_editor || !m_editor->hasModel())
        return;
    m_editor->revealFind(opts.forceRevealReplace);
    m_findWidgetVisible = true;
}

FindController::FindController(ScintillaEditorWidget *editor) : CommonFindController(editor) {}

void FindController::replace()
{
    // 对位 :replace：单项替换（本仓替换词来自 FindWidget 输入面；控制器只触发替换行呈现）。
    if (m_editor && m_editor->hasModel())
        m_editor->revealFind(true);
}

void FindController::replaceAll()
{
    // 对位 :replaceAll：全部替换（替换词由 FindWidget 装配面提供，控制器契约层登记触发面）。
    if (m_editor && m_editor->hasModel())
        m_editor->revealFind(true);
}

QString FindController::getGlobalBufferTerm()
{
    // 对位 :getGlobalBufferTerm（全局剪贴板查找词）——本仓无全局剪贴板服务面，返回空串。
    return QString();
}

void FindController::start(const IFindStartOptions &opts) { CommonFindController::start(opts); }

// ---- findController.ts:618 / :667 启动 Action ----

StartFindWithArgsAction::StartFindWithArgsAction()
    : EditorAction({QString::fromLatin1(findModel::StartFindAction), QStringLiteral("Find")})
{
}

QVariant StartFindWithArgsAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                      const QVariantMap &args)
{
    IFindStartOptions opts;
    opts.forceRevealReplace = args.value(QStringLiteral("replace")).toBool();
    CommonFindController::get(editor)->start(opts);
    return QVariant();
}

StartFindWithSelectionAction::StartFindWithSelectionAction()
    : EditorAction({QStringLiteral("editor.action.startFindWithSelection"), QStringLiteral("Find with Selection")})
{
}

QVariant StartFindWithSelectionAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                           const QVariantMap &)
{
    IFindStartOptions opts;
    opts.seedSearchStringFromSelection = QStringLiteral("single");
    CommonFindController::get(editor)->start(opts);
    return QVariant();
}

// ---- findController.ts:703 / :935 抽象匹配 Action ----

MatchFindAction::MatchFindAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant MatchFindAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                              const QVariantMap &)
{
    _run(CommonFindController::get(editor));
    return QVariant();
}

MoveToMatchFindAction::MoveToMatchFindAction()
    : EditorAction({QStringLiteral("editor.action.moveToNextOccurrence"), QStringLiteral("Move to Next Occurrence")})
{
}

QVariant MoveToMatchFindAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *,
                                    const QVariantMap &)
{
    // 对位 :run：移动到匹配（本仓光标移动面由 Scintilla 命令承担，契约层登记）。
    return QVariant();
}

SelectionMatchFindAction::SelectionMatchFindAction(const IActionOptions &opts) : EditorAction(opts) {}

QVariant SelectionMatchFindAction::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor,
                                       const QVariantMap &)
{
    _run(CommonFindController::get(editor));
    return QVariant();
}

NextSelectionMatchFindAction::NextSelectionMatchFindAction()
    : SelectionMatchFindAction(
          {QStringLiteral("editor.action.selectionAddNext"), QStringLiteral("Add Selection To Next Find Match")})
{
}

bool NextSelectionMatchFindAction::_run(CommonFindController *) { return true; }

PreviousSelectionMatchFindAction::PreviousSelectionMatchFindAction()
    : SelectionMatchFindAction({QStringLiteral("editor.action.selectionAddPrevious"),
                                QStringLiteral("Add Selection To Previous Find Match")})
{
}

bool PreviousSelectionMatchFindAction::_run(CommonFindController *) { return true; }

std::unique_ptr<nextpilot::plotscope::base::IDisposable> registerFindActions()
{
    using nextpilot::plotscope::scintillaeditor::ScintillaEditorWidget;

    // 两条命令的登记句柄收进 DisposableStore（对位基准 base/common/lifecycle.ts 的 DisposableStore）。
    auto store = std::make_unique<nextpilot::plotscope::base::DisposableStore>();

    // 对位 VSCode `actions.find`（findController.ts:61 / Ctrl+F）：显示查找浮层。
    store->add(nextpilot::plotscope::commands::commandsRegistry()
                   .registerCommand(
                       QString::fromLatin1(findModel::StartFindAction),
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
            .registerCommand(QString::fromLatin1(findModel::StartFindReplaceAction),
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
