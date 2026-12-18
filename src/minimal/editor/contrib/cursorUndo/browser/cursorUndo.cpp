#include "editor/contrib/cursorUndo/browser/cursorUndo.h"

#include "editor/browser/editorBrowser.h"

namespace nextpilot::plotscope::editor {

namespace {
using editor::ICodeEditor;

// 对位基准 :76-96：selection 变化记账（基准 :92 "keep the cursor undo stack bounded"
// 的栈上限常量）。
constexpr int kMaxStackSize = 50;

// 从编辑器取当前状态（对位 :38-44 CursorState/StackElement 构造）。
StackElement currentState(editor::ICodeEditor *editor)
{
    StackElement el;
    el.selection = editor->getSelection();
    el.firstLineVisible = editor->firstVisibleLine(); // 滚动行号收敛进载体助手
    return el;
}

// 栈元素等价（对位 CursorState.equals 与 StackElement 的滚动位比较合并；载体差异 3 用于幂等去重）。
bool statesEqual(const StackElement &lhs, const StackElement &rhs)
{
    return core::Selection::selectionsEqual(lhs.selection, rhs.selection) &&
           lhs.firstLineVisible == rhs.firstLineVisible;
}

} // namespace

CursorUndoRedoController::CursorUndoRedoController(editor::ICodeEditor *editor, QObject *parent)
    : QObject(parent), m_editor(editor)
{
    // 对位基准 :76 onDidChangeCursorSelection 记账入口：接编辑器选择变化通知。
    // 用宿主的 selectionChanged 而非 updateUi：后者由 Scintilla idle 定时器派发，可编程
    // 改选区时可能不发/迟发（载体差异 3），而契约要求每次变化都通知。
    if (m_editor)
        m_prevState = currentState(m_editor);
    m_hasPrevState = m_editor != nullptr;
    m_disposables.add(editor->onDidChangeCursorSelection([this](const auto &) { onDidChangeCursorSelection(); }));
}

CursorUndoRedoController *CursorUndoRedoController::get(editor::ICodeEditor *editor)
{
    // 对位 :50：editor.getContribution<ID> 的类型化包装。
    return static_cast<CursorUndoRedoController *>(editor->getContribution(ID));
}

void CursorUndoRedoController::dispose()
{
    // 栈清空（基准继承 Disposable 无独立 dispose；本仓 IEditorContribution 契约需显式 dispose）。
    m_undoStack.clear();
    m_redoStack.clear();
    m_disposables.dispose();
}

void CursorUndoRedoController::onDidChangeCursorSelection()
{
    // 对位基准 :76-96：push 的是变化前状态 prevState（与栈顶去重），redo 清空，
    // 上限 50（基准 :91-92 "keep the cursor undo stack bounded"）。
    // 载体差异 3：宿主两路发通知（setSelection 同步补发 + SCN_UPDATEUI），故记账幂等——
    // 先比「当前态 vs 上次记录态」，相同即视为重复通知，不入栈。
    if (m_isCursorUndoRedo || !m_editor)
        return;
    const StackElement current = currentState(m_editor);
    if (m_hasPrevState && !statesEqual(m_prevState, current))
    {
        const bool equalToLastUndoStack = !m_undoStack.isEmpty() && statesEqual(m_undoStack.last(), m_prevState);
        if (!equalToLastUndoStack)
        {
            m_undoStack.append(m_prevState);
            m_redoStack.clear();
            if (m_undoStack.size() > kMaxStackSize)
                m_undoStack.removeFirst();
        }
        m_prevState = current;
    }
    else if (!m_hasPrevState)
    {
        m_prevState = current;
        m_hasPrevState = true;
    }
}

void CursorUndoRedoController::applyState(const StackElement &state)
{
    // 对位 :117-125：置 _isCursorUndoRedo 防回环，恢复选区与滚动。
    m_isCursorUndoRedo = true;
    m_editor->setSelection(state.selection);
    m_editor->setFirstVisibleLine(state.firstLineVisible); // 滚动行号收敛进载体助手
    m_isCursorUndoRedo = false;
    // 防回环期间吞掉了这轮通知，记账基准跟到落地态，避免下次变化把旧态重复入栈。
    m_prevState = currentState(m_editor);
    m_hasPrevState = true;
}

void CursorUndoRedoController::cursorUndo()
{
    // 对位 :99-106：撤销栈顶出栈 → 当前状态入重做栈 → 应用。
    if (m_undoStack.isEmpty())
        return;
    const StackElement top = m_undoStack.takeLast();
    m_redoStack.append(currentState(m_editor));
    applyState(top);
}

void CursorUndoRedoController::cursorRedo()
{
    // 对位基准 :108-115：重做栈顶出栈 → 当前状态入撤销栈（无去重）→ 应用。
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
    QVariant run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &) override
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
        // 对位 :161 registerEditorContribution(..., Eager)。
        registerEditorContribution(
            QString::fromUtf8(CursorUndoRedoController::ID),
            [](editor::ICodeEditor *editor) -> IEditorContribution * {
                return new CursorUndoRedoController(editor, editor->getDomNode());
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

QVariant CursorUndo::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &)
{
    if (auto *controller = CursorUndoRedoController::get(editor))
        controller->cursorUndo();
    return QVariant();
}

CursorRedo::CursorRedo()
    : EditorAction(IActionOptions{QStringLiteral("cursorRedo"), QStringLiteral("Cursor Redo"), {}, {}, {}, {}})
{
}

QVariant CursorRedo::run(const instantiation::ServicesAccessor &, editor::ICodeEditor *editor, const QVariantMap &)
{
    if (auto *controller = CursorUndoRedoController::get(editor))
        controller->cursorRedo();
    return QVariant();
}

} // namespace nextpilot::plotscope::editor
