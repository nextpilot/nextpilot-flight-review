#pragma once

#include "base/common/lifecycle.h"

#include <memory>

namespace nextpilot::plotscope::workbench {

// 对位 VSCode workbench/contrib/codeEditor/browser/toggleWordWrap.ts:
// `EditorAction` + `editor.action.toggleWordWrap` 的命令注册段。
// 作用于当前聚焦的 Scintilla 编辑器；返回登记句柄，dispose 即撤销命令。
std::unique_ptr<nextpilot::plotscope::base::IDisposable> registerToggleWordWrapAction();

} // namespace nextpilot::plotscope::workbench
