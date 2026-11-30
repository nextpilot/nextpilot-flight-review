#pragma once

// 工作台内置工作台视图的**声明半 + 注册半**：minimal 组合根在 startup 内先
// declareBuiltinWorkbenchViews 再 registerWorkbenchViews；两类都在 gui 侧 TU，
// 工厂实现留 gui/views，ps_assembly 不 include 任何 gui 头。
//
// 调用时序（gui_main / test_gui）：先 declareBuiltinWorkbenchViews（声明进
// views.registry），后本函数（provider 登记）——两半都先于 MainWindow::build。

namespace nextpilot::plotscope::instantiation {
class InstantiationService;
}

namespace nextpilot::plotscope::workbench {

// 注册 core.workbench 的 view provider。幂等：registerViewProvider 先到者为准。
// services 无 views.registry（未装配）时返回 false，不硬造。
bool registerWorkbenchViews(instantiation::InstantiationService *services);
// 声明半：sidebar/panel 容器与 output/diagnostics 视图；provider 由 registerWorkbenchViews 装。
bool declareBuiltinWorkbenchViews(instantiation::InstantiationService *services);

} // namespace nextpilot::plotscope::workbench
