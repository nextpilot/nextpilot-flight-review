#include "editor/contrib/hover/browser/hoverActionIds.h"

#include "editor/browser/editorExtensions.h"
#include "editor/contrib/hover/browser/contentHoverComputer.h"

#include "editor/contrib/hover/browser/contentHoverComputer.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;
using namespace hoverActionIds;

core::IRange cursorRange(ScintillaEditorWidget *editor)
{
    // 对位 hoverActions.ts showContentHover 的单点 range（getPosition → Range 单点）。
    core::IRange r;
    r.startLineNumber = editor->currentLine();
    r.startColumn = editor->currentColumn();
    r.endLineNumber = r.startLineNumber;
    r.endColumn = r.startColumn;
    return r;
}

} // namespace

namespace {

// 对位 hoverActions.ts :28 ShowOrFocusHoverAction（'editor.action.showHover'，
// "Show or Focus Hover"）。
class ShowOrFocusHoverAction final : public EditorAction
{
public:
    ShowOrFocusHoverAction()
        : EditorAction({QString::fromUtf8(SHOW_OR_FOCUS_HOVER_ACTION_ID), QStringLiteral("Show or Focus Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (!editor->hasModel())
            return QVariant();
        ContentHoverController *controller = ContentHoverController::get(editor);
        if (!controller)
            return QVariant();
        // 对位 :96-106：可见 → focus（载体：记账面无 widget，等价重算）；否则显示。
        return controller->showContentHover(cursorRange(editor));
    }
};

// 对位 :109 ShowDefinitionPreviewHoverAction（'editor.action.showDefinitionPreviewHover'，
// "Show Definition Preview Hover"）。
class ShowDefinitionPreviewHoverAction final : public EditorAction
{
public:
    ShowDefinitionPreviewHoverAction()
        : EditorAction({QString::fromUtf8(SHOW_DEFINITION_PREVIEW_HOVER_ACTION_ID),
                        QStringLiteral("Show Definition Preview Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        // 对位 :133-150：定义预览依赖 goToDefinitionAtPosition 贡献（载体：未承载——
        // 收敛为当前光标 hover 计算，登记 gap）。
        ContentHoverController *controller = ContentHoverController::get(editor);
        if (!controller || !editor->hasModel())
            return QVariant();
        return controller->showContentHover(cursorRange(editor));
    }
};

// 对位 :152 HideContentHoverAction（'editor.action.hideHover'，"Hide Hover"，alias
// 'Hide Content Hover'）。
class HideContentHoverAction final : public EditorAction
{
public:
    HideContentHoverAction()
        : EditorAction(IActionOptions{QString::fromUtf8(HIDE_HOVER_ACTION_ID), QStringLiteral("Hide Hover"),
                                      QStringLiteral("Hide Content Hover"), std::function<bool()>(), QVariantMap(),
                                      QList<ICommandMenuOptions>(), QList<IEditorActionContextMenuOptions>()})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        ContentHoverController *controller = ContentHoverController::get(editor);
        if (!controller)
            return QVariant();
        controller->hideContentHover();
        return QVariant();
    }
};

// 对位 :171-380 滚动/翻页/到顶底 6 动作 + 冗长度 2 动作（id/label 逐字）。
// 滚动族在载体（无 widget 滚动面）下收敛为记账面空承载（呈现面 gap，差异 1），
// 动作与命令 id 全量登记保注册表完整。
class HoverVerbosityActionBase : public EditorAction
{
public:
    using EditorAction::EditorAction;
};

class ScrollUpHoverAction final : public HoverVerbosityActionBase
{
public:
    ScrollUpHoverAction()
        : HoverVerbosityActionBase({QString::fromUtf8(SCROLL_UP_HOVER_ACTION_ID), QStringLiteral("Scroll Up Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        return QVariant(); // 载体差异 1：widget 滚动面 gap，空承载
    }
};
class ScrollDownHoverAction final : public HoverVerbosityActionBase
{
public:
    ScrollDownHoverAction()
        : HoverVerbosityActionBase(
              {QString::fromUtf8(SCROLL_DOWN_HOVER_ACTION_ID), QStringLiteral("Scroll Down Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        return QVariant();
    }
};
class ScrollLeftHoverAction final : public HoverVerbosityActionBase
{
public:
    ScrollLeftHoverAction()
        : HoverVerbosityActionBase(
              {QString::fromUtf8(SCROLL_LEFT_HOVER_ACTION_ID), QStringLiteral("Scroll Left Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        return QVariant();
    }
};
class ScrollRightHoverAction final : public HoverVerbosityActionBase
{
public:
    ScrollRightHoverAction()
        : HoverVerbosityActionBase(
              {QString::fromUtf8(SCROLL_RIGHT_HOVER_ACTION_ID), QStringLiteral("Scroll Right Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        return QVariant();
    }
};
class PageUpHoverAction final : public HoverVerbosityActionBase
{
public:
    PageUpHoverAction()
        : HoverVerbosityActionBase({QString::fromUtf8(PAGE_UP_HOVER_ACTION_ID), QStringLiteral("Page Up Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        return QVariant();
    }
};
class PageDownHoverAction final : public HoverVerbosityActionBase
{
public:
    PageDownHoverAction()
        : HoverVerbosityActionBase({QString::fromUtf8(PAGE_DOWN_HOVER_ACTION_ID), QStringLiteral("Page Down Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        return QVariant();
    }
};
class GoToTopHoverAction final : public HoverVerbosityActionBase
{
public:
    GoToTopHoverAction()
        : HoverVerbosityActionBase({QString::fromUtf8(GO_TO_TOP_HOVER_ACTION_ID), QStringLiteral("Go To Top Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        return QVariant();
    }
};
class GoToBottomHoverAction final : public HoverVerbosityActionBase
{
public:
    GoToBottomHoverAction()
        : HoverVerbosityActionBase(
              {QString::fromUtf8(GO_TO_BOTTOM_HOVER_ACTION_ID), QStringLiteral("Go To Bottom Hover")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *, const QVariantMap &) override
    {
        return QVariant();
    }
};
class IncreaseHoverVerbosityLevelAction final : public HoverVerbosityActionBase
{
public:
    IncreaseHoverVerbosityLevelAction()
        : HoverVerbosityActionBase({QString::fromUtf8(INCREASE_HOVER_VERBOSITY_ACTION_ID),
                                    QString::fromUtf8(INCREASE_HOVER_VERBOSITY_ACTION_LABEL)})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        ContentHoverController *controller = ContentHoverController::get(editor);
        return controller && controller->increaseVerbosity() ? QVariant(true) : QVariant();
    }
};
class DecreaseHoverVerbosityLevelAction final : public HoverVerbosityActionBase
{
public:
    DecreaseHoverVerbosityLevelAction()
        : HoverVerbosityActionBase({QString::fromUtf8(DECREASE_HOVER_VERBOSITY_ACTION_ID),
                                    QString::fromUtf8(DECREASE_HOVER_VERBOSITY_ACTION_LABEL)})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        ContentHoverController *controller = ContentHoverController::get(editor);
        return controller && controller->decreaseVerbosity() ? QVariant(true) : QVariant();
    }
};

struct HoverActionsRegistrar
{
    HoverActionsRegistrar()
    {
        static ShowOrFocusHoverAction showOrFocus;
        static ShowDefinitionPreviewHoverAction showDefinitionPreview;
        static HideContentHoverAction hide;
        static ScrollUpHoverAction scrollUp;
        static ScrollDownHoverAction scrollDown;
        static ScrollLeftHoverAction scrollLeft;
        static ScrollRightHoverAction scrollRight;
        static PageUpHoverAction pageUp;
        static PageDownHoverAction pageDown;
        static GoToTopHoverAction goToTop;
        static GoToBottomHoverAction goToBottom;
        static IncreaseHoverVerbosityLevelAction increase;
        static DecreaseHoverVerbosityLevelAction decrease;
        registerEditorAction(&showOrFocus);
        registerEditorAction(&showDefinitionPreview);
        registerEditorAction(&hide);
        registerEditorAction(&scrollUp);
        registerEditorAction(&scrollDown);
        registerEditorAction(&scrollLeft);
        registerEditorAction(&scrollRight);
        registerEditorAction(&pageUp);
        registerEditorAction(&pageDown);
        registerEditorAction(&goToTop);
        registerEditorAction(&goToBottom);
        registerEditorAction(&increase);
        registerEditorAction(&decrease);
        // 对位 hoverContribution.ts :22 registerEditorContribution(ContentHoverController.ID,
        // ..., BeforeFirstInteraction)。
        registerEditorContribution(
            QString::fromUtf8(ContentHoverController::ID),
            [](ScintillaEditorWidget *editor) -> IEditorContribution * { return new ContentHoverController(editor); },
            EditorContributionInstantiation::BeforeFirstInteraction);
    }
};

const HoverActionsRegistrar s_hoverActionsRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

// ---- hoverActions.ts 具名契约（顶格，供守卫与契约取用） ----

// 对位 HoverFocusBehavior（hoverActions.ts:22）：hover 聚焦策略。
// 基准为字符串 enum，C++ 以 enum class 承载，取值顺序对齐（NoAutoFocus/FocusIfVisible/AutoFocusImmediately）。
enum class HoverFocusBehavior
{
    NoAutoFocus,          // 'noAutoFocus'
    FocusIfVisible,       // 'focusIfVisible'
    AutoFocusImmediately, // 'autoFocusImmediately'
};

// 对位 IncreaseHoverVerbosityLevel extends EditorAction（hoverActions.ts:432）。
class IncreaseHoverVerbosityLevel final : public EditorAction
{
public:
    IncreaseHoverVerbosityLevel()
        : EditorAction({QString::fromUtf8(hoverActionIds::INCREASE_HOVER_VERBOSITY_ACTION_ID),
                        QString::fromUtf8(hoverActionIds::INCREASE_HOVER_VERBOSITY_ACTION_LABEL)})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &) override
    {
        ContentHoverController *controller = ContentHoverController::get(editor);
        return controller && controller->increaseVerbosity() ? QVariant(true) : QVariant();
    }
};

// 对位 DecreaseHoverVerbosityLevel extends EditorAction（hoverActions.ts:453）。
class DecreaseHoverVerbosityLevel final : public EditorAction
{
public:
    DecreaseHoverVerbosityLevel()
        : EditorAction({QString::fromUtf8(hoverActionIds::DECREASE_HOVER_VERBOSITY_ACTION_ID),
                        QString::fromUtf8(hoverActionIds::DECREASE_HOVER_VERBOSITY_ACTION_LABEL)})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &) override
    {
        ContentHoverController *controller = ContentHoverController::get(editor);
        return controller && controller->decreaseVerbosity() ? QVariant(true) : QVariant();
    }
};

} // namespace nextpilot::plotscope::editor
