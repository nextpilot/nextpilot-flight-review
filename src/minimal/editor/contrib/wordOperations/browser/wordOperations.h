#pragma once

// wordOperations.h —— 对位 VSCode `editor/contrib/wordOperations/browser/wordOperations.ts`
// （1.148.0，540 行）：词移动/词删除命令面。
//
// 基准出处：MoveWordCommand(:33) 族（CursorWordStartLeft :101 … CursorWordAccessibilityRightSelect
// :303，19 个 cursor 命令 id :106-308）、DeleteWordCommand(:323) 族（deleteWordStartLeft :397 …
// deleteWordRight :458，6 个 id）、DeleteInsideWord(:470 EditorAction 'deleteInsideWord')。
// 注册面 :518-540。
//
// 载体差异（登记）：
//   1. 基准词移动走 WordSelection/word classifier（含 wordSeparators 配置）；本仓以
//      Scintilla 词原语承载：cursorWordStart*Left→SCI_WORDLEFT、cursorWordEnd*Left→
//      SCI_WORDLEFTEND、cursorWordStart*Right→SCI_WORDRIGHT、cursorWordEnd*Right→
//      SCI_WORDRIGHTEND，select 变体走 SCI_*EXTEND。wordSeparators 自定义词界不承载
//      （登记 gap，Scintilla 词表为固定语义）。
//   2. cursorWordLeft/Right（基准 :128/:243 含分隔符边界分类）→ SCI_WORDLEFT/RIGHT 近似
//      （camel 子词级 SCI_WORDPARTLEFT/RIGHT 不用于此，语义面登记）。
//   3. cursorWordAccessibility*（基准 :180-207 为读屏词计数承载）→ 与普通词移动同义
//      （登记差异：a11y 播报面由宿主无障碍层另行承载）。
//   4. DeleteWordCommand 族的"词界+空白吞并"逻辑（:370-465）→ SCI_DELWORDLEFT/
//      SCI_DELWORDRIGHT + 词位计算承载，边界细节（词中/词间分类）按 Scintilla 语义。
//   5. 多选区（基准全部命令）→ 单区间（头注同 linesOperations）。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

// （无新增公共契约：词命令面全部经 EditorCommand 注册，类为本单元私有）

} // namespace nextpilot::plotscope::editor
