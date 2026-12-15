#pragma once

// multicursor.h —— 对位 VSCode `editor/contrib/multicursor/browser/multicursor.ts`
// （1.148.0，944 行）的命令入口面。
//
// 基准出处（命令 id ↔ 行号）：insertCursorAbove(:50) insertCursorBelow(:98)
// insertCursorAtEndOfEachLineSelected(:154) addCursorsToBottom(:208) addCursorsToTop(:240)
// addSelectionToNextFindMatch(:729) addSelectionToPreviousFindMatch(:753)
// moveSelectionToNextFindMatch(:772) moveSelectionToPreviousFindMatch(:790)
// selectHighlights(:817 附近) changeAll(AddSelectionInsameMultiCursor 系)。
//
// 载体差异（登记，同路线图 C1 multiCursor 条目）：
//   本仓编辑器单选区（Scintilla 单 selection 承载），多光标语义不可承载——命令 id
//   与入口逐字注册，动作语义按单区间降级：
//     insertCursorAbove/Below → 光标上/下移一行（多光标展开的区间退化）；
//     insertCursorAtEndOfEachLineSelected/addCursorsToBottom/ToTop → 保留选区行末/行首光标；
//     addSelectionToNextFindMatch/Previous → SCI 多目标查找的下一/上一匹配选区；
//     moveSelectionToNext/PreviousFindMatch → 同 add（单区间无 move 维度）；
//     selectHighlights/changeAll → 全文档选中当前词的全部出现（单区间 = 唯一词选区）。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

// （命令入口面，无新增公共契约）

} // namespace nextpilot::plotscope::editor
