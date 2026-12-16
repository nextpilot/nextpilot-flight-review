#include "editor/contrib/anchorSelect/browser/anchorSelect.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

using scintillaeditor::ScintillaEditorWidget;

// 载体差异 6：锚点可视标记 indicator 槽 11（槽位分配表：8 定义悬停 / 9 链接悬停 /
// 10 括号匹配 / 11 选区锚点）。
constexpr int kAnchorIndicator = 11;

// ---- SelectionAnchorController 实现（对位 anchorSelect.ts:26-98，公开命名空间）----

SelectionAnchorController::SelectionAnchorController(ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 载体差异 6：selection-anchor 类样式 → INDIC_FULLBOX 灰框（INDICSFORE 基准无对应色）。
    m_editor->send(SCI_INDICSETSTYLE, kAnchorIndicator, INDIC_FULLBOX);
    m_editor->send(SCI_INDICSETFORE, kAnchorIndicator, 0x808080);
}

SelectionAnchorController *SelectionAnchorController::get(ScintillaEditorWidget *editor)
{
    // 对位 :30 editor.getContribution<ID> 的类型化包装。
    return static_cast<SelectionAnchorController *>(editor->getContribution(ID));
}

void SelectionAnchorController::dispose()
{
    cancelSelectionAnchor(); // 对位 :95 dispose → cancelSelectionAnchor
    m_editor = nullptr;
}

void SelectionAnchorController::setSelectionAnchor()
{
    if (!m_editor)
        return; // 对位 :45 hasModel 早退
    // 对位 :48-53：先清旧装饰再在新光标位加 decoration；载体差异 1 → 字节位存储 +
    // indicator 槽 11 标记。
    const int pos = static_cast<int>(m_editor->send(SCI_GETCURRENTPOS));
    m_editor->send(SCI_SETINDICATORCURRENT, kAnchorIndicator);
    m_editor->send(SCI_INDICATORCLEARRANGE, 0, m_editor->send(SCI_GETLENGTH));
    m_anchorOffset = pos;
    m_editor->send(SCI_INDICATORFILLRANGE, m_anchorOffset, 1);
    // 载体差异 4：alert 播报不承载；载体差异 2：context key → isAnchorSet()。
}

void SelectionAnchorController::goToSelectionAnchor()
{
    if (!m_editor || m_anchorOffset < 0) // 对位 :66-67 decorationId 判空
        return;
    m_editor->send(SCI_GOTOPOS, m_anchorOffset); // 对位 :70 setPosition(anchor 起点位置)
}

void SelectionAnchorController::selectFromAnchorToCursor()
{
    if (!m_editor || m_anchorOffset < 0) // 对位 :75-77
        return;
    const int caret = static_cast<int>(m_editor->send(SCI_GETCURRENTPOS));
    // 对位 :80-82：Selection.fromPositions(anchor 起点位置, position)。
    m_editor->send(SCI_SETSEL, m_anchorOffset, caret);
    cancelSelectionAnchor(); // 对位 :83
}

void SelectionAnchorController::cancelSelectionAnchor()
{
    if (m_anchorOffset < 0) // 对位 :86 decorationId 判空
        return;
    if (m_editor)
    {
        m_editor->send(SCI_SETINDICATORCURRENT, kAnchorIndicator);
        m_editor->send(SCI_INDICATORCLEARRANGE, m_anchorOffset, 1); // 对位 :89 removeDecoration
    }
    m_anchorOffset = -1;
}

namespace {

class SetSelectionAnchor final : public EditorAction
{
public:
    SetSelectionAnchor()
        : EditorAction({QStringLiteral("editor.action.setSelectionAnchor"), QStringLiteral("Set Selection Anchor")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (SelectionAnchorController *c = SelectionAnchorController::get(editor))
            c->setSelectionAnchor(); // 对位 :110
        return QVariant();
    }
};

class GoToSelectionAnchor final : public EditorAction
{
public:
    GoToSelectionAnchor()
        : EditorAction({QStringLiteral("editor.action.goToSelectionAnchor"), QStringLiteral("Go to Selection Anchor")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (SelectionAnchorController *c = SelectionAnchorController::get(editor))
            c->goToSelectionAnchor(); // 对位 :121（precondition SelectionAnchorSet → run 内判空）
        return QVariant();
    }
};

class SelectFromAnchorToCursor final : public EditorAction
{
public:
    SelectFromAnchorToCursor()
        : EditorAction({QStringLiteral("editor.action.selectFromAnchorToCursor"),
                        QStringLiteral("Select from Anchor to Cursor")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (SelectionAnchorController *c = SelectionAnchorController::get(editor))
            c->selectFromAnchorToCursor(); // 对位 :135
        return QVariant();
    }
};

class CancelSelectionAnchor final : public EditorAction
{
public:
    CancelSelectionAnchor()
        : EditorAction(
              {QStringLiteral("editor.action.cancelSelectionAnchor"), QStringLiteral("Cancel Selection Anchor")})
    {
    }
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (SelectionAnchorController *c = SelectionAnchorController::get(editor))
            c->cancelSelectionAnchor(); // 对位 :147
        return QVariant();
    }
};

class AnchorSelectRegistrar
{
public:
    AnchorSelectRegistrar()
    {
        // 对位 :215 registerEditorContribution(..., Lazy)。
        registerEditorContribution(
            QString::fromUtf8(SelectionAnchorController::ID),
            [](ScintillaEditorWidget *editor) -> IEditorContribution * {
                return new SelectionAnchorController(editor, editor);
            },
            EditorContributionInstantiation::Lazy);
        static SetSelectionAnchor set;
        static GoToSelectionAnchor goTo;
        static SelectFromAnchorToCursor select;
        static CancelSelectionAnchor cancel;
        registerEditorAction(&set);
        registerEditorAction(&goTo);
        registerEditorAction(&select);
        registerEditorAction(&cancel);
    }
};

const AnchorSelectRegistrar s_anchorSelectRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

} // namespace nextpilot::plotscope::editor
