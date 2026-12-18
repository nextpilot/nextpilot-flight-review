#pragma once

// wordPartOperations.h —— 对位 VSCode `editor/contrib/wordPartOperations/browser/wordPartOperations.ts`
// （1.148.0，157 行）：camel 子词（word part）导航与删除命令面。
//
// 基准具名契约（一比一，含继承链）：
//   DeleteWordPartLeft(:18)/DeleteWordPartRight(:43) extends DeleteWordCommand、
//   WordPartLeftCommand(:70)/WordPartRightCommand(:113) extends MoveWordCommand、
//   CursorWordPartLeft(:75)/CursorWordPartLeftSelect(:94)/CursorWordPartRight(:118)/
//   CursorWordPartRightSelect(:134)。别名 cursorWordPartStartLeft*（:92/:111）。
//   基类 DeleteWordCommand/MoveWordCommand 来自 wordOperations.h（对位基准同文件 import）。
//
// 载体差异（登记）：
//   1. 基准 WordPartOperations.moveWordPartLeft/Right（cursorWordOperations.ts，camel/
//      snake 子词分类 + 多光标判据）→ Scintilla 原生 SCI_WORDPARTLEFT/LEXTEND/RIGHT/
//      RIGHTEXTEND 承载（子词分类语义由 Scintilla 内核承担）。
//   2. 删除变体（DeleteWordCommand 基类）→ 词位计算 + scintillaEdit::replaceRange 承载。
//   3. registerCommandAlias（:92/:111）→ commandsRegistry().registerCommandAlias 承载。
//   4. 基准 kbOpts 仅 mac 键位（primary: 0）→ 键位数据面不承载（同各单元 kbOpts 差异）。

#include "editor/contrib/wordOperations/browser/wordOperations.h"

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

// 对位 DeleteWordPartLeft（:18 extends DeleteWordCommand，'deleteWordPartLeft'）。
class DeleteWordPartLeft : public DeleteWordCommand
{
public:
    DeleteWordPartLeft();

protected:
    void _delete(editor::ICodeEditor *editor) const override;
};

// 对位 DeleteWordPartRight（:43 extends DeleteWordCommand，'deleteWordPartRight'）。
class DeleteWordPartRight : public DeleteWordCommand
{
public:
    DeleteWordPartRight();

protected:
    void _delete(editor::ICodeEditor *editor) const override;
};

// 对位 WordPartLeftCommand（:70 extends MoveWordCommand）：_move → 左子词消息。
class WordPartLeftCommand : public MoveWordCommand
{
public:
    using MoveWordCommand::MoveWordCommand;

protected:
    void _move(editor::ICodeEditor *editor) const override;
};

// 对位 CursorWordPartLeft（:75 extends WordPartLeftCommand，'cursorWordPartLeft'）。
class CursorWordPartLeft : public WordPartLeftCommand
{
public:
    CursorWordPartLeft();
};

// 对位 CursorWordPartLeftSelect（:94 extends WordPartLeftCommand，'cursorWordPartLeftSelect'）。
class CursorWordPartLeftSelect : public WordPartLeftCommand
{
public:
    CursorWordPartLeftSelect();
};

// 对位 WordPartRightCommand（:113 extends MoveWordCommand）：_move → 右子词消息。
class WordPartRightCommand : public MoveWordCommand
{
public:
    using MoveWordCommand::MoveWordCommand;

protected:
    void _move(editor::ICodeEditor *editor) const override;
};

// 对位 CursorWordPartRight（:118 extends WordPartRightCommand，'cursorWordPartRight'）。
class CursorWordPartRight : public WordPartRightCommand
{
public:
    CursorWordPartRight();
};

// 对位 CursorWordPartRightSelect（:134 extends WordPartRightCommand，'cursorWordPartRightSelect'）。
class CursorWordPartRightSelect : public WordPartRightCommand
{
public:
    CursorWordPartRightSelect();
};

} // namespace nextpilot::plotscope::editor
