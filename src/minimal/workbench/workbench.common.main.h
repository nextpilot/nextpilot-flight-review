#pragma once

// 对位 VSCode `src/vs/workbench/workbench.common.main.ts`：集中 `registerSingleton` 全部壳服务。
// 只登记 descriptor，不建实例；实例化在 `Workbench.startup()` → `initServices()`。

namespace nextpilot::plotscope::workbench {

// 把壳服务的 descriptor 登记进 `instantiation::getSingletonServiceDescriptors()`。
// 新增壳服务只在这里加一行，不改组合根编排。
void registerWorkbenchServices();

} // namespace nextpilot::plotscope::workbench
