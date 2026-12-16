#pragma once

// insertFinalNewLine.h —— 对位 VSCode `editor/contrib/insertFinalNewLine/browser/`
// insertFinalNewLine.ts（1.148.0，31 行）+ insertFinalNewLineCommand.ts（41 行）。
//
// 基准出处：InsertFinalNewLineAction（insertFinalNewLine.ts:11 'editor.action.insertFinalNewLine'，
// :22-28 run：pushUndoStop + executeCommands([InsertFinalNewLineCommand])）、
// InsertFinalNewLineCommand（command:10-31）+ insertFinalNewLine 生成函数（:35-39）。
//
// 载体差异（登记）：
//   1. 基准 ICommand（getEditOperations + builder.trackSelection → computeCursorState
//      返回被跟踪选区）→ insertFinalNewLine(editor) 直改承载：文档末尾插入 EOL 后恢复
//      原选区（trackSelection 保位语义）。
//   2. 基准 EOL 取 model.getEOL() → SCI_GETEOLMODE 换算（ScintillaEditUtil 同构）。

namespace nextpilot::plotscope::editor {
// （无新增公共契约：动作为本单元私有，命令载体为自由函数）
} // namespace nextpilot::plotscope::editor
