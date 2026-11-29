# AGENTS.md · gui/（L5 外壳与视图）

> 目录归属权威见 [`../LAYERS.md`](../../LAYERS.md)。

## 本目录是什么

**Qt Widgets 装配层**：shell/（MainWindow、Ribbon/Dock 容器、外壳装配、工作台服务实现）、views/（绘图视图与功能视图）、其余共享 UI 基础设施。注意：模块 `*_gui` 与 `uischema_widgets`/`fastplot` 同样构造控件，本层不是唯一控件来源。

## 允许放

- 窗口/停靠/页签/主题/参数表单渲染（uischema_widgets 消费方）
- 工作台服务实现（`ViewsService`/`EditorService`/`StatusbarService`：声明读回、创建摆放、状态推送；GUI 反向不知业务）
- 各功能视图：读注册表数据、发意图，不自持业务状态

## 禁止放

- 业务格式解析、数据源生命周期、领域判断逻辑（那些在 modules/toolbox/libs）
- 对 shell/ 的依赖（gui 由其自身入口构造 App，方向只能 shell→gui 装配，不许反向）
- 把运行态藏进窗口对象（状态归 AppContext/SettingsStore，GUI 只展示与发意图）
- 绕过声明面直接 new 模块的面板（面板一律经 views/editor 声明 + provider 注册）

## 外壳在装载链里的位置（契约见 `../LAYERS.md`「UI 归属与装载契约」）

装载链：GUI 可执行文件链接各模块/扩展的 `*_gui` OBJECT 库 → 进程启动静态注册声明与 provider → `ExtensionService::activateByEvent` → 模块 `onAttach` 请求面板 → **`ViewsService`/`EditorService` 创建 → `Layout` 放置**（状态推送走 `StatusbarService`）。外壳只做路由与放置，**不认识任何业务面板**——新增功能视图靠工厂自注册，shell/ 零改动；发现 shell/ 要 include 某个业务面板头，就是装配违规。

## Activity Bar 与 Side Bar

- Activity Bar 固定 48px，只放数据、脚本、分析、诊断；绘图不进 Activity Bar。
- 模块用 `contributes().activities` 声明入口（宿主经装配层 ContributionsInstaller 灌回，裁定 52442006 Step 3）：id、标签、图标、排序、对应 ribbon 页、左栏 section 面板类型、可选中央面板。
- 点击 activity 由 `ActivitybarPart` 切换 Activity 选中态、左栏 section 与 ribbon 页；中央面板请求交回外壳，按声明走 `ViewsService`/`EditorService`（provider 由装配期注册）。
- 左侧视图各自是独立 dock（数据源、脚本文件…），可在 Primary Side Bar、Secondary Side Bar、Panel 之间拖动并浮动；Activity Bar 接收视图拖入后生成图标并从左槽聚焦。
- 左栏 section 与旧页签的区别：同栏面板不再互斥成 tab，由 activity 决定可见性。
- `Ctrl+B` 只切整栏显隐。badge 走 `setActivityBadge`。配置键：`ui.activityBar.order`、`ui.activityBar.visible`、`ui.sideBar.visible`、`ui.sideBar.width`。

## 动手前自查

1. 这段代码能 headless 跑吗？能 → 它可能不该在 gui（通用机制去 libs，功能 headless 部分去 modules/）；不能 → 必须只活在本层
2. 新视图要取数：走意图层（与脚本/CLI 同一路径），禁止直捅 Dataset 内部或 Rust FFI
3. 领域专属面板的"形态"归扩展（contributes.views 声明 + gui 侧 provider 实现），通用视图层禁止长成领域杂物箱

## 壳的对外缝（模块并行开发口径）

壳（`shell/` + `parts/`）已冻结，模块可以并行改：每个模块只碰自己的 `*_gui`/`onAttach`/contributes，不动本目录。

### 模块只看得到这些缝

- 契约头：`IViewsService` / `IEditorService` / `IStatusbarService`（`src/libs/workbench/include/`）
- 声明面：`contributes()`（views / viewsContainers / activities / ribbonPages / ribbonGroups / actions / customEditors / statusbar / colors）
- 运行面：`CommandService`（意图与命令同一入口）、`MenuRegistry`（`menubar/<pageId>` + group）
- 视图 provider 注册：装配期 `installXxxViewFactories`
- 服务取用：`views.readback` / `editor.readback` / `vscode.statusbar`

### 壳不认识的东西（新增也不许进壳）

- 任何模块 id（`data.*` / `plot.*` / `protocol.*` / `report.*` / `script.*` / `analysis.*` / `automotive.*`）的特判分支
- 任何业务面板类型、业务对话框、业务枚举
- 模块间协作：走 `AppContext` / 意图层，不许 shell 牵线

**归壳**： 窗口骨架、`Layout`（ADS 唯一持有者）、各 `Part` 的区域状态、命令/快捷键/设置宿主、状态栏条目与排布、Activity 编排、ribbon 装配。

**归模块**：自己的 action id 与语义、自己的视图 provider、自己的 contributes 声明、自己的命令/意图处理、自己的 GUI 交互（对话框）。

### 通用派发（壳里不再有任何按 id 的分支）

`MainWindow::dispatchAction` 是四段通用路由，按 id 逐段问，不认语义：

1. `CommandService` 命中同名 handler → 执行命令（参数由动作的 `data` 包成 `{"data": ...}`）；
2. `DialogLauncherHub` 命中同 id 启动器 → 交给模块呈现层弹对话框（`PS_REGISTER_DIALOG_LAUNCHER`，未注册即 no-op）；
3. 视图动作 `dispatchViewAction(actionId, params, ...)`；
4. 回落到动作声明的 `intentOp` → `CommandService::execute(intent)`；没声明就提示"动作未声明意图"。

### 迁移样板（已完成：plot / data / script / workspace）

- plot：`modules/plot/gui/PlotCommands.cpp` 注册 `plot.type.*`、`figure.grid`、`plot.grid.*`、`plot.grid.menu`、`plot.export.*`、`plot.screenshot`、`plot.series.removeSelected`。
- data：`modules/data/gui/DataCommands.cpp` 按 `data.source.` 前缀注册加载命令；`app.action.openData` 走对话框启动器。
- script：`modules/script/gui/ScriptCommands.cpp` 注册 `app.action.runScript` 的启动器（选文件 → `script.run` 意图）。
- workspace：`modules/workspace/gui/WorkspaceCommands.cpp` 注册 `workspace.open`/`workspace.save` 的启动器（选/输预设名 → `workspace.preset.*` 意图）。

### 壳自有命令（workbench 层，不进模块）

`palette.show`、`quick.switch`、`view.toggleSideBar/AuxZone/Panel`、`view.toggleDock.<view>`、`editor.next/close`、`preferences.keybindings`、`file.screenshot/exportSettings/saveLayout/importLayout`、`layout.save/import`、`help.about`。实现都在 `runShellAction`，经 `registerShellCommands` 挂 handler。

**唯一保留的模块意图调用**：`restoreSessionSnapshot` 在 `startup.recovery=full` 时发 `data.workspace.restore` —— 这是"壳发起的工作台生命周期请求"（恢复现场），不是对模块动作的特判处理。

**新增模块口径**：只在自己的 `*_gui` 里 `registerCommand` 或 `PS_REGISTER_DIALOG_LAUNCHER`，一行都不许改 `shell/` + `parts/`。
