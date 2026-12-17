#include "editor/contrib/cursorUndo/browser/cursorUndo.h"

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"
#include "Scintilla.h"

namespace nextpilot::plotscope::editor {

namespace {
using scintillaeditor::ScintillaEditorWidget;

// 对位基准 :77-96：selection 变化记账（上限 20，基准 :92 "keep the cursor undo stack
// bounded" 常量）。
constexpr int kMaxStackSize = 50;

// 从编辑器取当前状态（对位 :38-44 CursorState/StackElement 构造）。
StackElement currentState(ScintillaEditorWidget *editor)
{
    StackElement el;
    el.selection = editor->getSelection();
    el.firstLineVisible = static_cast<int>(editor->send(SCI_GETFIRSTVISIBLELINE)) + 1;
    return el;
}

} // namespace

CursorUndoRedoController::CursorUndoRedoController(ScintillaEditorWidget *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 对位基准 :77 onDidChangeCursorSelection 记账入口：接编辑器选择变化通知。
    connect(editor, &ScintillaEditBase::updateUi, this, [this]() { onDidChangeCursorSelection(); });
}

CursorUndoRedoController *CursorUndoRedoController::get(ScintillaEditorWidget *editor)
{
    // 对位 :50：editor.getContribution<ID> 的类型化包装。
    return static_cast<CursorUndoRedoController *>(editor->getContribution(ID));
}

void CursorUndoRedoController::dispose()
{
    // 对位 :71 dispose：栈清空（贡献生命周期由编辑器父子树兜底）。
    m_undoStack.clear();
    m_redoStack.clear();
}

void CursorUndoRedoController::onDidChangeCursorSelection()
{
    // 对位基准 :83-106：push 的是变化前状态 prevState（与栈顶去重），redo 清空，
    // 上限 50（基准 :99 "keep the cursor undo stack bounded"）。Scintilla updateUi
    // 不携带旧状态（载体差异）：以 m_prevState 缓存上次事件状态承载。
    if (m_isCursorUndoRedo)
        return;
    if (m_hasPrevState)
    {
        const bool equalToLastUndoStack =
            !m_undoStack.isEmpty() &&
            core::Selection::selectionsEqual(m_undoStack.last().selection, m_prevState.selection) &&
            m_undoStack.last().firstLineVisible == m_prevState.firstLineVisible;
        if (!equalToLastUndoStack)
        {
            m_undoStack.append(m_prevState);
            m_redoStack.clear();
            if (m_undoStack.size() > kMaxStackSize)
                m_undoStack.removeFirst();
        }
    }
    m_prevState = currentState(m_editor);
    m_hasPrevState = true;
}

void CursorUndoRedoController::applyState(const StackElement &state)
{
    // 对位 :117-125：置 _isCursorUndoRedo 防回环，恢复选区与滚动。
    m_isCursorUndoRedo = true;
    m_editor->setSelection(state.selection);
    m_editor->send(SCI_SETFIRSTVISIBLELINE, state.firstLineVisible - 1);
    m_isCursorUndoRedo = false;
}

void CursorUndoRedoController::cursorUndo()
{
    // 对位 :125-131：撤销栈顶出栈 → 当前状态入重做栈 → 应用。
    if (m_undoStack.isEmpty())
        return;
    const StackElement top = m_undoStack.takeLast();
    m_redoStack.append(currentState(m_editor));
    applyState(top);
}

void CursorUndoRedoController::cursorRedo()
{
    // 对位基准 :134-139：重做栈顶出栈 → 当前状态入撤销栈（无去重）→ 应用。
    if (m_redoStack.isEmpty())
        return;
    const StackElement top = m_redoStack.takeLast();
    m_undoStack.append(currentState(m_editor));
    applyState(top);
}

namespace {

// 对位 CursorUndo（cursorUndo.ts:128）/ CursorRedo（:147）。
class CursorUndoAction final : public EditorAction
{
public:
    CursorUndoAction() : EditorAction({QStringLiteral("cursorUndo"), QStringLiteral("Cursor Undo")}) {}
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (CursorUndoRedoController *c = CursorUndoRedoController::get(editor))
            c->cursorUndo();
        return QVariant();
    }
};

class CursorRedoAction final : public EditorAction
{
public:
    CursorRedoAction() : EditorAction({QStringLiteral("cursorRedo"), QStringLiteral("Cursor Redo")}) {}
    QVariant run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &) override
    {
        if (CursorUndoRedoController *c = CursorUndoRedoController::get(editor))
            c->cursorRedo();
        return QVariant();
    }
};

struct CursorUndoRegistrar
{
    CursorUndoRegistrar()
    {
        static CursorUndoAction undo;
        static CursorRedoAction redo;
        registerEditorAction(&undo);
        registerEditorAction(&redo);
        // 对位 :166 registerEditorContribution(..., Eager)。
        registerEditorContribution(
            QString::fromUtf8(CursorUndoRedoController::ID),
            [](ScintillaEditorWidget *editor) -> IEditorContribution * {
                return new CursorUndoRedoController(editor, editor);
            },
            EditorContributionInstantiation::Eager);
    }
};

const CursorUndoRegistrar s_cursorUndoRegistrar; // NOLINT(bugprone-throwing-static-initialization)

} // namespace

// ---- CursorUndo / CursorRedo（cursorUndo.ts:128/147） ----

CursorUndo::CursorUndo()
    : EditorAction(IActionOptions{QStringLiteral("cursorUndo"), QStringLiteral("Cursor Undo"), {}, {}, {}, {}})
{
}

QVariant CursorUndo::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &)
{
    if (auto *controller = CursorUndoRedoController::get(editor))
        controller->cursorUndo();
    return QVariant();
}

CursorRedo::CursorRedo()
    : EditorAction(IActionOptions{QStringLiteral("cursorRedo"), QStringLiteral("Cursor Redo"), {}, {}, {}, {}})
{
}

QVariant CursorRedo::run(const instantiation::ServicesAccessor &, ScintillaEditorWidget *editor, const QVariantMap &)
{
    if (auto *controller = CursorUndoRedoController::get(editor))
        controller->cursorRedo();
    return QVariant();
}

} // namespace nextpilot::plotscope::editor
