#pragma once

// linesOperations.h —— 对位 VSCode `editor/contrib/linesOperations/browser/linesOperations.ts`
// 的 EditorAction 命令面（1.148.0，1416 行，26 个命令 id）。
//
// 基准出处（id ↔ folding 式行号）：copyLinesUpAction(:81) copyLinesDownAction(:104)
// duplicateSelection(:128) moveLinesUpAction(:196) moveLinesDownAction(:219)
// sortLinesAscending(:279) sortLinesDescending(:291) removeDuplicateLines(:301)
// reverseLines(:377) trimTrailingWhitespace(:457) deleteLines(:511) indentLines(:614)
// outdentLines(:640) insertLineBefore(:658) insertLineAfter(:684) deleteAllLeft(:746)
// deleteAllRight(:824) joinLines(:900) transpose(:1060) transformToUppercase(:1159)
// transformToLowercase(:1174) transformToTitlecase(:1222) transformToSnakecase(:1248)
// transformToCamelcase(:1271) transformToPascalcase(:1299)。
//
// 载体差异（登记）：
//   1. 基准经 executeCommands/MoveLinesCommand/SortLinesCommand 等模型编辑接口；
//      本仓走 ScintillaEditUtil（SCI 目标范围读写，见该头文件的登记差异）。
//   2. moveLines 的 autoIndent 语义（基准 moveLinesCommand.ts 按语言缩进重排）：
//      SCI_MOVESELECTEDLINESUP/DOWN 平移承载，缩进不重排（登记 gap，语言层无
//      indent 计算入口时的等价承载）。
//   3. 多光标语义（基准全部命令支持 selections 数组）：单区间承载，选区语义按
//      当前单一选区登记（路线图 C1 multiCursor 登记差异同源）。
//   4. transformToSnakecase/Camelcase/Pascalcase 的正则词界切分按基准实现
//      （:1240-1416 的 caseBoundary/singleLetters 正则语义）。
//   5. kbOpts/menuOpts 呈现面不落 editor 层（editorExtensions.h 文件头块注释）。

#include <QCollator>

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

// 对位 SortLinesCommand.getCollator（sortLinesCommand.ts:14）：区域感知排序器。
QCollator sortLinesCollator();

} // namespace nextpilot::plotscope::editor
