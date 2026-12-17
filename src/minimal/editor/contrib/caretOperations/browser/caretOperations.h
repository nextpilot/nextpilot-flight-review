#pragma once

// caretOperations.h —— 对位 VSCode `editor/contrib/caretOperations/browser/caretOperations.ts`
// （1.148.0，67 行）：字符换位与选区字符左右搬移。
//
// 基准出处：TransposeLettersAction（caretOperations.ts:15 'editor.action.transposeLetters'，
// :44-88 run）、MoveCaretLeft/RightAction（:46-66，经 MoveCaretAction 基类 :15）+ 两命令载体
// transpose.ts / moveCaretCommand.ts。
//
// 载体差异（登记）：
//   1. transpose.ts 的字符左右邻位走 MoveOperations.left/rightPosition（UTF-16 码元语义，
//      含代理对步进）；本仓 Scintilla 字节文档以 SCI_POSITIONBEFORE/AFTER 承载（UTF-8
//      字素步进，登记差异）。
//   2. moveCaretCommand.ts 的 ICommand（getEditOperations + computeCursorState）→
//      moveCaretLeft/Right(editor, selection, left) 直改函数承载（undo 组内两段
//      target-replace 组合，见 cpp）。
//   3. 多选区（基准 selections 循环）→ 单区间（头注同 linesOperations）。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

// moveCaretCommand.ts 承载（载体差异 2）：选区字符搬移（须单行非空选区）。
// 返回是否发生了搬移；成功后选区按 computeCursorState（:46-54）整体偏移 ±1 列。
bool moveCaretLeft(scintillaeditor::ScintillaEditorWidget *editor);
bool moveCaretRight(scintillaeditor::ScintillaEditorWidget *editor);

// 对位 caretOperations.ts:13 MoveCaretAction extends EditorAction（左右搬移共享基类）。
// 基准构造 (left: boolean, opts: IActionOptions)：left 决定搬移方向，run 转调
// moveCaretLeft/Right（载体差异 2：基准 executeCommands→函数承载）。
class MoveCaretAction : public EditorAction
{
public:
    MoveCaretAction(bool left, const IActionOptions &opts);
    QVariant run(const instantiation::ServicesAccessor &accessor, scintillaeditor::ScintillaEditorWidget *editor,
                 const QVariantMap &args) override;

protected:
    bool m_left;
};

// 对位 caretOperations.ts:46 MoveCaretLeftAction extends MoveCaretAction（:57 run）。
class MoveCaretLeftAction final : public MoveCaretAction
{
public:
    MoveCaretLeftAction();
};

// 对位 caretOperations.ts:55 MoveCaretRightAction extends MoveCaretAction（:66 run）。
class MoveCaretRightAction final : public MoveCaretAction
{
public:
    MoveCaretRightAction();
};

} // namespace nextpilot::plotscope::editor
