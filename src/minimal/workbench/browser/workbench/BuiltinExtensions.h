#pragma once

namespace nextpilot::plotscope::workbench {

class WorkbenchStarter;

// 标准内置装配清单：shell 声明、builtinViews 声明、Settings contribution。
// 只允许 WorkbenchStarter 调用；新增标准内置功能改这里，不改入口。
void registerStandardBuiltinExtensions(WorkbenchStarter &starter);

} // namespace nextpilot::plotscope::workbench
