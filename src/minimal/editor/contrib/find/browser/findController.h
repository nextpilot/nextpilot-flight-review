#pragma once

#include "base/common/lifecycle.h"

#include <memory>

namespace nextpilot::plotscope::editor {

// 对位 VSCode editor/contrib/find/browser/findController.ts 的命令注册段：
//   actions.find（Ctrl+F）与 editor.action.startFindReplaceAction（Ctrl+H）。
// 语义：作用于当前聚焦的 Scintilla 编辑器；无模型时早退（基准 `!editor.hasModel()`）。
// 返回登记句柄，dispose 即撤销命令（对位基准 IDisposable）。
std::unique_ptr<nextpilot::plotscope::base::IDisposable> registerFindActions();

} // namespace nextpilot::plotscope::editor
