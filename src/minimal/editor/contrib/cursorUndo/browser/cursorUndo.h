#pragma once

// cursorUndo.h —— 对位 VSCode `editor/contrib/cursorUndo/browser/cursorUndo.ts`
// （1.148.0，199 行）：光标状态撤销/重做。
//
// 基准出处：CursorState(:16) StackElement(:38) CursorUndoRedoController(:46 Eager 贡献，
// ID 'editor.contrib.cursorUndoRedo' :49) CursorUndo('cursorUndo' :128) /
// CursorRedo('cursorRedo' :147)，注册 :162-166。
//
// 载体差异（登记）：
//   1. 基准栈元素存全部 selections + scrollTop/scrollLeft；本仓单区间承载（路线图
//      multiCursor 登记差异同源）：StackElement 存单一 Selection + 滚动位置。
//   2. 栈上限、onDidChangeCursorSelection 记账、_isCursorUndoRedo 防回环（:55-115）
//      语义逐字；编辑器 undo/redo 触发的 selection 变化不入栈（基准 :85-90 同款判断——
//      本仓以 QSharedPointer<bool> 哨兵承载 undo 联动过滤）。
//   3. 通知面（:77 onDidChangeCursorSelection）→ 编辑器宿主信号 selectionChanged 承载：
//      Scintilla 的 SCN_UPDATEUI 由 idle 定时器派发，且可编程改选区不 arm idler，只靠
//      updateUi 会漏发/迟发；宿主在 setSelection 与 updateUi 两路都发，记账按「当前态
//      与上次记录态是否相等」幂等去重，重复通知不重复入栈。

#include "base/common/lifecycle.h"
#include <QObject>

#include "editor/browser/editorExtensions.h"
#include "editor/common/core/selection.h"

namespace nextpilot::plotscope::editor {

// 对位 CursorState（cursorUndo.ts:16）：一次光标状态快照（selections + equals）。
// 与 cursorCommon.ts 的同名 CursorState 语义不同（此处仅撤销栈用），按基准分别承载，
// 以子 namespace 规避 C++ 同名冲突（口径：重名换 namespace）。
namespace cursorundo {
struct CursorState
{
    explicit CursorState(core::Selection selection) : selection(std::move(selection)) {}
    // 对位 equals（:25）。
    bool equals(const CursorState &other) const { return core::Selection::selectionsEqual(selection, other.selection); }
    core::Selection selection;
};
} // namespace cursorundo

// 对位 StackElement（cursorUndo.ts:38）。
struct StackElement
{
    core::Selection selection; // 单区间承载（头注 1）
    int firstLineVisible = 1;  // scrollTop 承载（1 基首可见行）
};

// 对位 CursorUndoRedoController（cursorUndo.ts:46，IEditorContribution Eager）。
class CursorUndoRedoController final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.cursorUndoRedo";                    // 对位 :49
    static CursorUndoRedoController *get(editor::ICodeEditor *editor);                    // 对位 :50

    explicit CursorUndoRedoController(editor::ICodeEditor *editor, QObject *parent = nullptr);

    void dispose() override;
    void onDidChangeCursorSelection(); // 对位 :77 记账入口
    void cursorUndo();                 // 对位 :125
    void cursorRedo();                 // 对位 :133

    // 测试/宿主观察面
    const QList<StackElement> &undoStack() const { return m_undoStack; }
    const QList<StackElement> &redoStack() const { return m_redoStack; }

private:
    void applyState(const StackElement &state); // 对位 :117

    editor::ICodeEditor *m_editor = nullptr;
    base::DisposableStore m_disposables; // 订阅契约事件的生命周期
    QList<StackElement> m_undoStack;
    QList<StackElement> m_redoStack;
    bool m_isCursorUndoRedo = false; // 对位 :55
    StackElement m_prevState;        // 载体差异：宿主通知不带旧状态，缓存上次记录态
    bool m_hasPrevState = false;
};

// 对位 CursorUndo extends EditorAction（cursorUndo.ts:128）：光标撤销动作（'cursorUndo'）。
class CursorUndo : public EditorAction
{
public:
    CursorUndo();
    QVariant run(const instantiation::ServicesAccessor &accessor, editor::ICodeEditor *editor,
                 const QVariantMap &args) override;
};

// 对位 CursorRedo extends EditorAction（cursorUndo.ts:147）：光标重做动作（'cursorRedo'）。
class CursorRedo : public EditorAction
{
public:
    CursorRedo();
    QVariant run(const instantiation::ServicesAccessor &accessor, editor::ICodeEditor *editor,
                 const QVariantMap &args) override;
};

} // namespace nextpilot::plotscope::editor
