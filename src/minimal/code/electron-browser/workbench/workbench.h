#pragma once

// workbench.h —— 对位 VSCode `src/vs/code/electron-browser/workbench/workbench.ts` 的渲染层 bootstrap。
//
// 基准分工（1.148.0 实测路径）：
//   * `vs/workbench/browser/workbench.ts` —— 工作台**本体**：parts / layout / 生命周期，
//     它不登记全局服务，services 由外层塞进 serviceCollection。
//   * `vs/code/electron-browser/workbench/workbench.ts` —— **组装者**（渲染层启动臂）：
//     `initServices()` 建 serviceCollection 并登记全局 descriptor → `new Workbench(...)`
//     → `workbench.startup()` → `workbench.open()`。
//
// 本仓口径：本 TU 承接"组装者"，工作台本体仍是 `workbench/browser/workbench.*`。
// 为什么现在才拆：原先组装段写在 `Workbench::startup()` 里（workbench/browser 反向依赖
// `registerWorkbenchServices()` 与产品 spec），是层级错位；拆开后 browser 层不再登记全局服务。
//
// 承载差异（如实记录）：
//   * 基准这里还负责 IPC / 窗口注册 / perf 标记（Electron 渲染进程特有）；本仓单进程单窗口，
//     这些在本层没有对应物，故只有"建容器 → 建工作台 → startup"三件事。

#include "product.h"

#include <QString>

#include <memory>

namespace nextpilot::plotscope::workbench {
class Workbench;
}

namespace nextpilot::plotscope::code::workbench {

// 对位 `workbench.ts` 的 initServices + createWorkbench：登记全局服务、建容器、构造并启动工作台。
// 失败（容器/服务不可用）返回 nullptr，调用方按"启动失败"处理，不做半启动。
std::unique_ptr<::nextpilot::plotscope::workbench::Workbench>
createWorkbench(const product::IProductConfiguration &spec, const QString &settingsPath, const QString &extensionsDir);

} // namespace nextpilot::plotscope::code::workbench
