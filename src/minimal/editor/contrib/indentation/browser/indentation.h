#pragma once

// indentation.h —— 对位 VSCode `editor/contrib/indentation/browser/indentation.ts`
// （1.148.0，653 行）的 EditorAction 命令面。
//
// 基准出处：IndentationToSpacesAction(:31 'editor.action.indentationToSpaces')
// IndentationToTabsAction(:67 'editor.action.indentationToTabs')
// ChangeIndentationSizeAction(:103，id = tabSize 数字字符串，弹 quick pick)
// IndentUsingTabs(:161 'editor.action.indentUsingTabs')
// IndentUsingSpaces(:177 'editor.action.indentUsingSpaces')
// ChangeTabDisplaySize(:193 'editor.action.changeTabDisplaySize')
// DetectIndentation(:209 'editor.action.detectIndentation')
// ReindentLinesAction(:237 'editor.action.reindentlines')
// ReindentSelectedLinesAction(:266 'editor.action.reindentselectedlines')，注册 :646-653。
//
// 载体差异（登记）：
//   1. 转换面：基准 IndentationToSpaces/ToTabs 经 model.findMatches 全模型正则替换；
//      本仓经 ScintillaEditUtil 全文档行前导空白转换（同语义）。
//   2. ChangeIndentationSizeAction 的 quick pick（:106-158）：基准经 IQuickInputService
//      弹选择器；本仓 quick input 呈现由 workbench 装配——动作接受 args["tabSize"]
//      直接应用（命令面板传参路径），无参且无宿主选择器时静默（登记 gap）。
//   3. DetectIndentation 走基准 model.detectIndentation → guessIndentation
//      （base/common/guessIndentation.ts）算法逐字承载（tab/空格计数 + tabSize 众数）。
//   4. ReindentLines/ReindentSelectedLines 依赖基准 AutoIndent 引擎
//      （ILanguageConfigurationService 的 indent 规则）——本仓语言层无该引擎，
//      基本承载经 format.triggerOnTypeFormatting（'\n' 缩进继承 + 括号加深，
//      E1-C2 gap 清理补录）；语言生态 indentRules 全量面随 E3 拉起）。

#include "editor/browser/editorExtensions.h"

namespace nextpilot::plotscope::editor {

// 对位 guessIndentation（base/common/guessIndentation.ts:14）：返回值对位
// IGuessedIndentation { insertSpaces, tabSize }。
struct IGuessedIndentation
{
    bool insertSpaces = true;
    int tabSize = 4;
};

IGuessedIndentation guessIndentation(const QByteArray &content, int defaultTabSize, bool defaultInsertSpaces);

} // namespace nextpilot::plotscope::editor
