#pragma once

// wordPartOperations.h —— 对位 VSCode `editor/contrib/wordPartOperations/browser/wordPartOperations.ts`
// （1.148.0，145 行）：camel 子词（word part）导航与删除命令面。
//
// 基准出处：DeleteWordPartLeft（:14 'deleteWordPartLeft'）/DeleteWordPartRight（:34
// 'deleteWordPartRight'）、CursorWordPartLeft（:58 'cursorWordPartLeft'）/
// CursorWordPartLeftSelect（:72 'cursorWordPartLeftSelect'）+ 别名
// 'cursorWordPartStartLeft'（:69）/ 'cursorWordPartStartLeftSelect'（:83）、
// CursorWordPartRight（:96）/CursorWordPartRightSelect（:110）+ 别名（:107/:121），
// 注册面 :123-145。
//
// 载体差异（登记）：
//   1. 基准 WordPartOperations.moveWordPartLeft/Right（cursorWordOperations.ts，camel/
//      snake 子词分类 + 多光标判据）→ Scintilla 原生 SCI_WORDPARTLEFT/LEXTEND/RIGHT/
//      RIGHTEXTEND 承载（子词分类语义由 Scintilla 内核承担，wordSeparators 配置面
//      不承载，同 wordOperations 头注 1）。
//   2. 删除变体（DeleteWordCommand 基类，whitespaceHeuristics 空白吞并）→ 词位计算 +
//      scintillaEdit::replaceRange 承载（空白吞并语义按 Scintilla 词表，登记差异）。
//   3. registerCommandAlias（:69/:83/:107/:121）→ 别名 id 同 handler 双注册承载。
//   4. 基准 kbOpts 仅 mac 键位（primary: 0）→ 键位数据面不承载（同各单元 kbOpts 差异）。

#include "editor/browser/widget/scintilla/ScintillaEditorWidget.h"

namespace nextpilot::plotscope::editor {
// （无新增公共契约：六命令为单元私有，经 EditorCommand 注册）
} // namespace nextpilot::plotscope::editor
