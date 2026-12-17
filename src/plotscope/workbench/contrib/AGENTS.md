# AGENTS.md · src/plotscope/workbench/contrib

`src/plotscope/workbench/contrib` 是 PlotScope 的 **Workbench Contribution** 层，不是 Extension 层。这里的包随产品目标编译、链接，由工作台在对应 `LifecyclePhase` 实例化。

## 登记面

- 实例级：`IWorkbenchContributionsRegistry::registerWorkbenchContribution(id, ctor, phase)`。
- 进程级：`registerWorkbenchContribution2(id, ctor, phase)`；`ctor` 是 `WorkbenchContributionCtor`（入参 ServicesAccessor 的工厂 callable），`phase` 用 `WorkbenchPhase`。每个 `Workbench` 组合根复制同一份清单，重复 id 拒绝。
- id 是稳定身份；诊断带 id，不靠 phase 定位。

## 没有 Extension 清单

Contribution **没有** `ExtensionDescription`、`activationEvents`、`contributes` 集中清单，也不走 `ExtensionService::bindContributedSurfaces()`。

声明面与 provider 都在 `initialize(InstantiationService&)` 里自己完成：

- 用 `IExtensionContributions` 的 `declare()` 声明 `commands`、`viewsContainers`、`views`、`customEditors`、`configuration` 等。
- 用 `registerEditorProvider`、`registerViewProvider` 等注册运行层 provider，owner 必须等于自己的 contribution id。
- `dispose()` 撤销自己注册的东西；工作台按注册逆序回收。

## 构建与链接

- target 用 `ps_contrib_<包>`；GUI 部分需要时再拆 `ps_contrib_<包>_gui`，headless 部分不链 Qt Widgets。
- 只链 `ps_minimal` 公开面与 Qt；不链 `ps_workbench_browser` / `ps_workbench_theme` 等外壳实现。
- `plotscope-minimal` 不链任何 `ps_contrib_*`；产品目标 `plotscope` 复用同一份 `gui_main.cpp`，只在链接面加需要的 contribution。
- 不在 `src/minimal` 写 `scripting` / Lua 或其他业务分支；注册靠链接后的静态登记生效，入口不 include contrib 头、不写工厂。

## 目录现状

- `src/plotscope/workbench/contrib/scripting`：已接入的普通 Contribution，target `ps_contrib_scripting`。
- `src/plotscope/workbench/contrib` 其余业务包（report / analysis / workspace / scripting / protocol / plotting / recording / dataload / mcp 等）：默认全量编译（`PS_WORKBENCH_ONLY=OFF`）编入，工作台模式（`ON`）跳过；按本契约维护，不恢复旧装配层（`Intent` / `ExtensionRegistry` / `App` / `Pack`）。
- 两个例外夹具两种模式都编，但都不进 `plotscope-minimal` 链接闭包：`src/plotscope/workbench/contrib/examples/hello`（示例库，演示内置 Extension `ExtensionDescription` + `registerBuiltinExtension`，不是普通 Contribution 模板）、`src/plotscope/workbench/contrib/scintillaeditor`（文本编辑器贡献，只链 `ps_minimal` + vendored scintilla/lexilla）。它们供 minimal 的扩展闭环 / 编辑器测试验收。

## 边界

- 包与包不互相 include、不互相链接；只经契约层协作。
- 不直接碰 `MainWindow`，不 `new` 别的包的面板，不把运行态藏进 Widget。
- 第三方 Extension 不属于这里：它走 `registerExtension` + 运行时扫描，住在 `src/plugin`（规划中）。
