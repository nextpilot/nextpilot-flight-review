#pragma once

// 工作台级 Ribbon 贡献声明。
//
// 分工：
//   - 区域（ActivityBarCompositeBar / PrimarySidebar / SecondarySidebar / Panel / Editor）
//     是工作台的代码常量，见 `workbench::ViewContainerLocation`，**不进** slot 注册表；
//   - 页签与分组登记在 MenuRegistry（MenuId + IMenuGroup），contributes 不设 ribbon 方言键；
//   - 工作台保留自己的页与分组：开始（产品级聚合页，暂留工作台，等出现独立 home 模块再迁）、
//     文件、视图；其余业务页（数据/绘图/脚本/协议/分析/报告）由各模块在 `onAttach`
//     的页/组由各模块经 contributes() 声明式贡献。
//
// 本文件是 app 骨架的配置（app 长什么样），不是 core 机制；声明面即
// contributes 数据面（VSCode 扩展点口径）。

#include "workbench/common/contributions.h"

namespace nextpilot::plotscope::commands {
class CommandsRegistry;
}

namespace nextpilot::plotscope::workbench {
class MenuRegistry;
}

namespace nextpilot::plotscope::workbench {

// 工作台级标准动作：骨架自带的 Ribbon 入口（文件/视图/导出/截图/帮助），直接落
// MenuRegistry（MenuId = menubar/<pageId>）；页/组归属与上方声明同源。
void registerWorkbenchActions(nextpilot::plotscope::workbench::MenuRegistry &menus,
                              nextpilot::plotscope::commands::CommandsRegistry &commands);

// 工作台骨架的 contributes 文档（owner = app.skeleton）：页/组与 registerWorkbenchActions 的
// 动作归属同源，经 ExtensionRegistry::mountContribution 进 contributes 数据面；
// 工作台从此不再独占一条插槽通道。
nextpilot::plotscope::workbench::IExtensionContributions shellContributes();

} // namespace nextpilot::plotscope::workbench
