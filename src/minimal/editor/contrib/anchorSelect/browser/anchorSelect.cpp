#include "editor/contrib/anchorSelect/browser/anchorSelect.h"

#include "editor/browser/editorBrowser.h"

namespace nextpilot::plotscope::editor {

using editor::ICodeEditor;

// ---- SelectionAnchorController 实现（对位 anchorSelect.ts:26-98，公开命名空间）----

SelectionAnchorController::SelectionAnchorController(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
}

SelectionAnchorController *SelectionAnchorController::get(editor::ICodeEditor *editor)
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
    if (!m_editor || !m_editor->hasModel())
        return; // 对位 :45 hasModel 早退
    // 对位 :48-53：先清旧装饰再在新光标位加 decoration（deltaDecorations + className）。
    const int pos = m_editor->getModel()->getOffsetAt(m_editor->getSelection().getPosition());
    m_anchorOffset = pos;
    const core::Position anchorPos = m_editor->getModel()->getPositionAt(pos);
    editor::IModelDeltaDecoration decoration;
    decoration.range = core::Range(anchorPos.lineNumber, anchorPos.column, anchorPos.lineNumber, anchorPos.column);
    decoration.options.className = QStringLiteral("selectionAnchor");
    m_anchorDecorationIds = m_editor->deltaDecorations(m_anchorDecorationIds, {decoration});
    // 载体差异 4：alert 播报不承载；载体差异 2：context key → isAnchorSet()。
}

void SelectionAnchorController::goToSelectionAnchor()
{
    if (!m_editor || !m_editor->hasModel() || m_anchorOffset < 0) // 对位 :66-67 decorationId 判空
        return;
    // 对位 :70 setPosition(anchor 起点位置)：置位走契约（清零 SCI_GOTOPOS）。
    m_editor->setPosition(m_editor->getModel()->getPositionAt(m_anchorOffset));
}

void SelectionAnchorController::selectFromAnchorToCursor()
{
    if (!m_editor || !m_editor->hasModel() || m_anchorOffset < 0) // 对位 :75-77
        return;
    // 光标字节位经契约 getOffsetAt 取得，置位走 setSelection
    // （清零 SCI_GETCURRENTPOS / SCI_SETSEL）。
    const int caret = m_editor->getModel()->getOffsetAt(m_editor->getSelection().getPosition());
    // 对位 :80-82：Selection.fromPositions(anchor 起点位置, position)。
    const core::Position anchorPos = m_editor->getModel()->getPositionAt(m_anchorOffset);
    const core::Position caretPos = m_editor->getModel()->getPositionAt(caret);
    m_editor->setSelection(core::Selection::liftSelection(
        core::Selection(anchorPos.lineNumber, anchorPos.column, caretPos.lineNumber, caretPos.column)));
    cancelSelectionAnchor(); // 对位 :83
}

void SelectionAnchorController::cancelSelectionAnchor()
{
    if (m_anchorOffset < 0) // 对位 :86 decorationId 判空
        return;
    if (m_editor && !m_anchorDecorationIds.isEmpty())
        m_editor->deltaDecorations(m_anchorDecorationIds, {}); // 对位 :89 removeDecoration
    m_anchorDecorationIds.clear();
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new SelectionAnchorController(editor, editor->getDomNode());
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
