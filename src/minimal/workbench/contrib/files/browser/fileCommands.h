#pragma once

// 对位 VSCode src/vs/workbench/contrib/files/browser/fileCommands.ts。
//
// 本仓先承载 explorer.openAndPassFocus（fileCommands.ts:129 的 registerCommand）；
// openWindowCommand / newWindowCommand 等随对应能力落地补齐。

#include "base/common/lifecycle.h"
#include "platform/actions/common/actions.h"

#include <functional>
#include <memory>
#include <vector>

namespace nextpilot::plotscope::workbench::files {

// 对位 fileCommands.ts:129 `id: 'explorer.openAndPassFocus'`。基准此处是内联字面量，
// 无常量名；本仓把它收成常量，字面量只留在 fileCommands.cpp。
constexpr const char *OPEN_AND_PASS_FOCUS_COMMAND_ID = "explorer.openAndPassFocus";

// 打开选中文件并把焦点交给编辑器（组合根/contribution 注入：本仓焦点转移由打开路径完成）。
using OpenAndPassFocusDelegate = std::function<void()>;

// 注册本文件的命令（对位 fileCommands.ts:129 的 registerCommand）。
std::vector<std::unique_ptr<base::IDisposable>> registerFileCommands(commands::CommandsRegistry &commands,
                                                                     const OpenAndPassFocusDelegate &openAndPassFocus);

} // namespace nextpilot::plotscope::workbench::files
