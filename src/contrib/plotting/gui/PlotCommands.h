#pragma once

// plot 的动作命令注册（GUI 呈现层）：VSCode 口径是「动作 = 命令」——
// 菜单/ribbon 条目只带 command id，执行面由 owner 自己注册 handler。
// 于是工作台里不再有 plot.* 的按 id 特判分支。

namespace nextpilot::plotscope::context {
class AppContext;
}
namespace nextpilot::plotscope::intent {
class IIntentExecutor;
}
namespace nextpilot::plotscope::instantiation {
class InstantiationService;
}

namespace nextpilot::plotscope::plot {

// 注册 plot 自己的动作命令（plot.type.*、figure.grid、plot.grid.*、
// plot.export.*、plot.screenshot、plot.series.removeSelected）。幂等。
bool installPlotCommands(instantiation::InstantiationService *services, context::AppContext *appCtx,
                         intent::IIntentExecutor *executor);

} // namespace nextpilot::plotscope::plot
