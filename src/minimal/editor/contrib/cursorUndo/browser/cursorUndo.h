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
//   2. 栈上限 20、onDidChangeCursorSelection 记账、_isCursorUndoRedo 防回环（:55-115）
//      语义逐字；编辑器 undo/redo 触发的 selection 变化不入栈（基准 :85-90 同款判断——
//      本仓以 QSharedPointer<bool> 哨兵承载 undo 联动过滤）。

#include <QObject>

#include "editor/browser/editorExtensions.h"
#include "editor/common/core/selection.h"

namespace nextpilot::plotscope::editor {

// 对位 StackElement（cursorUndo.ts:38）。
struct CursorStackElement
{
    core::Selection selection; // 单区间承载（头注 1）
    int firstLineVisible = 1;  // scrollTop 承载（1 基首可见行）
};

// 对位 CursorUndoRedoController（cursorUndo.ts:46，IEditorContribution Eager）。
class CursorUndoRedoController final : public QObject, public IEditorContribution
{
public:
    static constexpr const char *ID = "editor.contrib.cursorUndoRedo";                    // 对位 :49
    static CursorUndoRedoController *get(scintillaeditor::ScintillaEditorWidget *editor); // 对位 :50

    explicit CursorUndoRedoController(scintillaeditor::ScintillaEditorWidget *editor, QObject *parent = nullptr);

    void dispose() override;
    void onDidChangeCursorSelection(); // 对位 :77 记账入口
    void cursorUndo();                 // 对位 :125
    void cursorRedo();                 // 对位 :133

    // 测试/宿主观察面
    const QList<CursorStackElement> &undoStack() const { return m_undoStack; }
    const QList<CursorStackElement> &redoStack() const { return m_redoStack; }

private:
    void applyState(const CursorStackElement &state); // 对位 :117

    scintillaeditor::ScintillaEditorWidget *m_editor = nullptr;
    QList<CursorStackElement> m_undoStack;
    QList<CursorStackElement> m_redoStack;
    bool m_isCursorUndoRedo = false; // 对位 :55
    CursorStackElement m_prevState;  // 载体差异：updateUi 不带旧状态，缓存上次状态
    bool m_hasPrevState = false;
};

} // namespace nextpilot::plotscope::editor
