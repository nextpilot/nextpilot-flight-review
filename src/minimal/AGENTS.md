# AGENTS.md · src/minimal

`src/minimal` 是参考 VSCode `1.148.0` 的**通用最小工作台**，不是 PlotScope 产品。它只做工作台：区域、页签、命令、通知、设置宿主、编辑器宿主，可独立发布并复用于其他应用。

## 参考基线

- 架构、原理、机制与命名以 `microsoft/vscode` tag `1.148.0` 为准；路径引用写 `vs/...` 原路径，不拿 `main` 当参照。
- **不引入 Node 和 Electron**：宿主是 Qt/C++ 进程，扩展加载走原生动态库或进程内 Contribution，不实现 JS extension host / Node RPC。
- ADS 承载 docking，SARibbon 承载顶部 ribbon，明确引入并保持现有实现；不按 VSCode 的 grid/titlebar 替换，不把 ADS/SARibbon 的类名当 VSCode 对位。

## 目录

- `base/`：无业务、无平台装配的基础契约与小工具（VSCode `vs/base` 对位）。
- `platform/`：可注入服务（instantiation、commands、configuration、theme、log、product、workspace 等）。
- `workbench/common`：工作台契约与服务接口；`workbench/browser`：Parts、Layout、Workbench；`workbench/contrib`：壳内置功能。
- `code/`：唯一入口 `gui_main.cpp`（`plotscope-minimal` / `plotscope`）与 `cli_main.cpp`。

## 硬线

- 壳不知道 PlotScope：不出现业务 id 字面量、不 include 任何业务头文件（含 `src/contrib`）、不链任何 `ps_contrib_*`、不写业务 op 分派表。
- `plotscope-minimal` 闭包只含 `ps_minimal` + 外壳库；业务包一个都不许进。
- `plotscope` 复用同一份 `gui_main.cpp`，产品差异只在链接面；不定义 `PS_PRODUCT_PLOTSCOPE`、不新增产品分支。
- 中央区只认 editor：新入口统一 `IEditorService::openEditor`，输入是 `ResourceRef`；`viewsContainers.area` 不接受 `central`。
- 设置只有单一 Settings editor（`workbench.editor.settings2`）；owner 只声明 `contributes.configuration`，壳负责渲染与持久化。
- 公开面是 `ps_minimal`；扩展只链它，不逐个链 `ps_workbench_browser` / `ps_theme_widgets`。

## 壳内功能怎么登记

- 行为型内置：`core.settings`、`core.workbench.files` 走 `IWorkbenchContributionsRegistry::registerWorkbenchContribution(id, descriptor, phase)`；`initialize()` 自己 `declare()` 并注册 provider，`dispose()` 自己撤销。
- 声明型内置：`core.workbench.shell`、`core.workbench` 走 `registerBuiltinExtension(description, factory)`；manifest 的 `contributes` 由 binder 挂载。
- 进程级登记用 `registerWorkbenchContribution2(id, descriptor, phase)`；重复 id 拒绝，诊断带 id。

## 守卫

- `tools/ci/check-architecture-contract.py`、`cmake/ArchitectureContractGuard.cmake`、`cmake/LayerContractGuard.cmake`、`cmake/ArchitectureGuard.cmake` 在 configure / preflight 强制上述边界；规则数据只有 `tools/ci/architecture_contract.py` 一份，只加严，不为绕过加豁免。
- `src/minimal` 可产 lib/dll/object/exe 供第三方复用；外围 CMake 负责把 minimal 与 contrib 编在一起，不反向改 minimal 源码。
