#pragma once

namespace nextpilot::plotscope::workbench {

class Workbench;

// 标准内置装配清单：shell 声明、builtinViews 声明、Settings contribution。
// 只由 Workbench::startup() 调用；新增标准内置功能改这里，不改入口。
void registerStandardBuiltinExtensions(Workbench &workbench);

} // namespace nextpilot::plotscope::workbench
