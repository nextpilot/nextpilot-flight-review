#pragma once

// clipboard.h —— 对位 VSCode `src/vs/editor/contrib/clipboard/browser/clipboard.ts`
// （1.148.0，commit 661626d0）。
//
// 基准出处：
//   · :27 CLIPBOARD_CONTEXT_MENU_GROUP（菜单分组 '9_cutcopypaste'）；
//   · :42 CutAction 的 id `editor.action.clipboardCutAction`（registerCommand 包裹注册）；
//   · :79 CopyAction 的 id `editor.action.clipboardCopyAction`；
//   · :119 PasteAction 的 id `editor.action.clipboardPasteAction`。
// 基准把三条命令的 id 写在各自的 `class …Action extends EditorAction` 的 super({ id: … }) 里，
// 命令 id 的对位 home 即本文件。
//
// 承载差异（登记）：
//   1. 基准的 handler 住在同文件的 CutAction/CopyAction/PasteAction 里，经 IClipboardService、
//      `ICodeEditor.trigger(Handler.Cut/Copy/Paste)` 与 supportsCut/supportsCopy/supportsPaste
//      平台探测落地。本仓这三条命令的注册与 handler 在 workbench 侧
//      （workbench/contrib/files/browser/fileActions.contribution.cpp，对位 fileActions.ts），
//      故此处只承载基准本文件的命令 id 常量；消费侧一律引用常量，字面量只留在本文件一处。
//   2. `supportsCut/supportsCopy/supportsPaste`（clipboard.ts:29-34）是浏览器 document 能力探测，
//      Scintilla/Qt 承载没有该探测面（C++/Qt 语言差异），不立符号。
//   3. `registerCommand<T extends Command>(command)` 包装（:36）与 `registerExecCommandImpl`
//      （:47 execCommand 兼容路）随第 1 条差异退化：Qt 侧直接注册 handler。

namespace nextpilot::plotscope::editor {
class ICodeEditor; // 前置声明：本头仅以指针持有编辑器契约面

namespace clipboard {

// 对位 clipboard.ts:42 / :79 / :119 三条命令 id（基准写在 CutAction / CopyAction / PasteAction）。
inline const char *const cutCommandId = "editor.action.clipboardCutAction";
inline const char *const copyCommandId = "editor.action.clipboardCopyAction";
inline const char *const pasteCommandId = "editor.action.clipboardPasteAction";

// 对位 clipboard.ts:27 CLIPBOARD_CONTEXT_MENU_GROUP（剪切/复制/粘贴的右键菜单分组）。
inline const char *const clipboardContextMenuGroup = "9_cutcopypaste";

} // namespace clipboard

} // namespace nextpilot::plotscope::editor
