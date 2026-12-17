#pragma once

// 对位 VSCode src/vs/workbench/browser/parts/editor/editorCommands.ts。
//
// 本仓先承载与本仓已落地能力对应的子集：编辑器组拆分（SPLIT_EDITOR，
// editorCommands.ts:79）。其余 close/move/focus 组命令随对应能力立项补齐，不预做空壳。
//
// 承载差异：基准 run 经 IEditorGroupsService（addGroup）拆分；本仓编辑器组由
// browser/parts/editor/editorPart 持有（Part 无 DI 访问器），故拆分动作由组合根注入。

#include "base/common/lifecycle.h"
#include "platform/actions/common/actions.h"

#include <functional>
#include <memory>
#include <vector>

namespace nextpilot::plotscope::workbench {

// 对位 editorCommands.ts:79 `export const SPLIT_EDITOR`。
constexpr const char *SPLIT_EDITOR = "workbench.action.splitEditor";

// 拆分动作的实际执行者（组合根注入，对应基准 splitEditor(editorGroupsService, ...)）。
// 返回 true 表示已拆分；false 表示当前不可拆（调用方负责提示）。
using SplitEditorDelegate = std::function<bool()>;

// 注册本文件的编辑器组命令（对位 registerSplitEditorCommands，editorCommands.ts:776）。
// 返回各命令注册的 disposable，调用方负责生命周期。
std::vector<std::unique_ptr<base::IDisposable>> registerEditorCommands(commands::CommandsRegistry &commands,
                                                                       MenuRegistry &menus,
                                                                       const SplitEditorDelegate &splitEditor);

} // namespace nextpilot::plotscope::workbench
