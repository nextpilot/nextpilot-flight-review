# 层契约

本文件是 `src/` 各目录定位与依赖的**唯一权威**。新增代码先在这里判归属，再动手；与任何文档冲突时以本文件为准。`cmake/LayerContractGuard.cmake` 与 `cmake/ArchitectureGuard.cmake` 按本文件执行判定——两者不一致时改守卫，不为绕开守卫而改判据。

## 物理布局（权威映射，新增代码先对表）

**层号按 target 名判定，不按物理目录**：`minimal/base/` 下同时有 L0 与 L1；`contrib/<包>/common/` 里放的是 L1 机制库，包本体才是 L4。目录只决定"东西放在哪个单元里"，层号由 target 名与依赖决定。

| 物理目录                                                                                     | 层  | target                                                                                                                                                                             | 内容                                                                                                                                             |
| -------------------------------------------------------------------------------------------- | :-: | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------ |
| `src/minimal/base/common/`                                                                   | L0  | `ps_foundation`                                                                                                                                                                    | Result / 事件 / 公共常量，无状态 INTERFACE                                                                                                       |
| `src/minimal/base/browser/`                                                                  | L1  | `ps_base_browser`                                                                                                                                                                  | 通用控件库 `base/browser/ui`（actionbar / compositebar / grid / iconRegistry），可给第三方复用，零业务                                           |
| `src/minimal/platform/instantiation/`                                                        | L1  | `ps_instantiation`                                                                                                                                                                 | 服务实例化注册（VSCode `platform/instantiation` 对位）                                                                                           |
| `src/minimal/platform/commands/`                                                             | L1  | `ps_commands`                                                                                                                                                                      | 命令注册表与命令执行（VSCode `platform/commands`）                                                                                               |
| `src/minimal/platform/contextkey/`                                                           | L1  | `ps_contextkey`                                                                                                                                                                    | `when` 表达式与三层作用域（VSCode `platform/contextkey`）                                                                                        |
| `src/minimal/platform/keybinding/`                                                           | L1  | `ps_keybinding`                                                                                                                                                                    | 键位规范化/冲突/绑定（VSCode `platform/keybinding`）                                                                                             |
| `src/minimal/platform/theme/`                                                                | L1  | `ps_theme`                                                                                                                                                                         | 主题 token 与取色契约                                                                                                                            |
| `src/minimal/platform/configuration/`                                                        | L1  | `ps_configuration`                                                                                                                                                                 | 配置服务（扁平 `scope/key`，无 default 层）                                                                                                      |
| `src/minimal/platform/log/`                                                                  | L1  | `ps_log`                                                                                                                                                                           | 日志通道                                                                                                                                         |
| `src/minimal/platform/product/common/`                                                       | L1  | `ps_product`                                                                                                                                                                       | 产品 spec（`ProductConfiguration`），窗口标题/关于页等身份来源                                                                                   |
| `src/minimal/platform/{workspace,environment,notification,dialogs,telemetry}/`               | L3  | `ps_workspace_service` · `ps_environment_service` · `ps_notification_service` · `ps_dialogs_service` · `ps_telemetry_service`                                                      | platform 服务实现（默认 headless 实现，UI 由上层注入）                                                                                           |
| `src/minimal/workbench/common/`                                                              | L3  | `ps_workbench` · `ps_views` · `ps_actions` · `ps_contributions`                                                                                                                    | 工作台契约：access 接口 + `vscode.*` 服务接口 + `IWorkbenchContribution`                                                                         |
| `src/minimal/workbench/common/include/`                                                      | L3  | 同上                                                                                                                                                                               | **唯一公开接口面**（只开抽象接口，见"强制机制"第 3 条）                                                                                          |
| `src/minimal/workbench/common/contributions/`                                                | L3  | `ps_contributions`                                                                                                                                                                 | `Contribution` / `IWorkbenchContribution` / `LifecyclePhase` / `WorkbenchContributionsRegistry` / `ContributionParser`（`ContributesDoc`）       |
| `src/minimal/workbench/browser/actions/`                                                     | L3  | `ps_workbench_actions`                                                                                                                                                             | 工作台动作注册面                                                                                                                                 |
| `src/minimal/workbench/services/statusbar/browser/`                                          | L3  | `ps_statusbar`                                                                                                                                                                     | 状态栏服务                                                                                                                                       |
| `src/minimal/workbench/services/{extensions,editor,themes}/`                                 | L3  | 编入 `ps_gui` / `ps_gui_theme`                                                                                                                                                     | 扩展服务（`ExtensionService` / `ExtensionScanner` / `NativeExtensionLoader` / `ExtensionDescription` / `ps_native_abi.h`）、编辑器服务、主题服务 |
| `src/minimal/workbench/browser/`                                                             | L5  | `ps_gui` · `ps_gui_theme`                                                                                                                                                          | 外壳：Parts（titlebar / activitybar / sidebar / panel / editor / statusbar / views）、Layout、`Workbench`                                        |
| `src/minimal/workbench/contrib/{files,settings,output,quickaccess,keybindings,diagnostics}/` | L5  | 编入 `ps_gui`                                                                                                                                                                      | 内置贡献（VSCode `workbench/contrib/*` 对位），随外壳库编译、不单独成 target                                                                     |
| `src/minimal/code/electron-browser/workbench/`                                               | L6  | `plotscope-minimal` · `plotscope`                                                                                                                                                  | GUI 入口 `gui_main.cpp`；`plotscope` 复用同一入口，额外链 `ps_contrib_scripting`                                                                 |
| `src/minimal/code/node/`                                                                     | L6  | `plotscope-minimal-cli`                                                                                                                                                            | headless CLI 入口与参数解析                                                                                                                      |
| `src/contrib/<包>/`                                                                          | L4  | `ps_contrib_dataset` · `ps_contrib_plot` · `ps_contrib_protocol` · `ps_contrib_analysis` · `ps_contrib_workspace` · `ps_contrib_report` · `ps_contrib_examples_hello` 及各 `*_gui` | 业务扩展包（`PS_WORKBENCH_ONLY=ON` 时不进构建）                                                                                                  |
| `src/contrib/scripting/`                                                                     | L4  | `ps_contrib_scripting`                                                                                                                                                             | 普通 Workbench Contribution：Lua 编辑器 + `LuaEngine`；工作台模式也编，只链产品目标，不进 minimal 闭包                                           |
| `src/contrib/common/{intent,registry,uischema}/`                                             | L1  | `ps_intent` · `ps_business_registry` · `ps_uischema` · `ps_uischema_widgets`                                                                                                       | 跨包共用的机制库（机制先行落在 contrib 公共区的过渡存放点，层号仍按 L1 判）                                                                      |
| `src/contrib/<包>/common/<机制库>/`                                                          | L1  | `ps_dataset` · `ps_recording` · `ps_protocol` · `ps_parser` · `fastplot` · `ps_arrow`                                                                                              | 单包引擎（数据集 / 录制 / 协议 / 解析 / 绘图），物理寄居包内                                                                                     |
| `src/contrib/dataset/common/dataset/kernel/`                                                 |  —  | Rust crate                                                                                                                                                                         | 数据平面（`ps-abi` / `ps-cache` / `ps-dag` / `ps-ndf` / `ps-ops`），只经 `ps_kernel.h` 一个 C ABI 头进入                                         |
| `src/contrib/tools/bench/`                                                                   | L6  | `plotscope-gui-bench`                                                                                                                                                              | 装配层基准（OFF 模式）                                                                                                                           |
| `src/3rdparty/`                                                                              |  —  | —                                                                                                                                                                                  | vendored 第三方（lua / saribbon / ads / nanoarrow），不改其内部实现                                                                              |

跨层 include 一律写相对 `src/` 的完整路径（`ps_minimal` 已把 `src/` 导出为 include 根），如 `#include "minimal/workbench/common/include/IViewsService.h"`。

## 术语定标（一律沿用 VSCode 原名，禁止自造同义词）

| 术语                | 名称         | 内容                                                                                                                    | 载体                                                        |
| ------------------- | ------------ | ----------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------- |
| **Extension**       | 扩展         | 一个可被装载的功能单元，分内置（编译进产品）与外部（运行期扫描加载）两种，二者没有本质区别，只差来源与通道              | `ExtensionDescription`                                      |
| **Contribution**    | 贡献点       | 扩展在某个 `LifecyclePhase` 上做的事（注册命令/视图/编辑器/配置），由注册表按阶段实例化、按注册逆序 `dispose`           | `IWorkbenchContribution` + `WorkbenchContributionsRegistry` |
| **ContributesDoc**  | 贡献清单     | 扩展声明面的纯数据表（`contributes.commands` / `views` / `customEditors` / `configuration` / `colors` …），只描述不执行 | `ContributionParser` 解析成 `ContributesDoc`                |
| **ActivationEvent** | 激活事件     | 扩展何时被激活（`*` / `onStartupFinished` / `onCommand:<id>`），字符串精确匹配                                          | `ExtensionService::activateByEvent`                         |
| **API 门面**        | `ps_minimal` | 空工作台对外的唯一导出面（INTERFACE 库），扩展只链它，不逐个链外壳实现                                                  | `src/CMakeLists.txt`                                        |

已退役、**不得作为现行架构概念出现在新增代码与新写文档中**的说法（描述退役历史、守卫拒绝回退的映射除外）：Module / Toolbox / Plugin、`Pack`、`mount()/unmount()`、"内部扩展 vs 外部扩展两层栈"。扩展只有 Extension 一种，内置与外部是同一种描述的不同来源。

## 依赖方向（严格向下，禁止逆向）

```text
L0  foundation                     Result / 事件 / 常量（INTERFACE，无状态）
     ↑
L1  机制能力库                      base/browser 控件库 · instantiation · commands · theme
                                    configuration · log · product
                                    + contrib/*/common 下的 dataset / recording / protocol
                                      parser / intent / business_registry / uischema
                                      uischema_widgets / fastplot / arrow
     ↑
L2  ——（空缺）                     原 core 过渡层已删除，编号保留以免历史引用断裂
     ↑
L3  工作台契约与服务                workbench/common 契约（workbench / views / actions / contributions）
                                    workbench_actions · statusbar · platform/*_service
     ↑
L4  扩展包                          contrib/<包>（业务器官 + 专属视图，headless 与 gui 分 target）
     ↑
L5  外壳                            ps_gui / ps_gui_theme（Parts · Layout · Workbench · 内置贡献）
     ↑
L6  入口                            plotscope-minimal（GUI）· plotscope（产品）· plotscope-minimal-cli（headless）
```

依赖只能从上层指向下层。**禁止下层依赖上层、禁止同层横向依赖**（L4 包之间尤其如此：包与包只经 L3 契约协作，不互相 include、不互相链接）。

## 各层定位卡

### L0 `minimal/base/common`（`ps_foundation`）

| 项       | 内容                                         |
| -------- | -------------------------------------------- |
| 定位     | 最底层纯契约：值类型、Result、事件、公共常量 |
| 放什么   | 无状态的值语义类型、模板、别名               |
| 禁放什么 | 任何有状态对象、Qt Widgets、业务逻辑         |
| 可依赖   | Qt::Core、系统库                             |

### L1 机制能力库

两处落点：`minimal/base/*` + `minimal/platform/{instantiation,commands,theme,configuration,log,product}`，以及 `contrib/<包>/common/*`。

| 项       | 内容                                                                |
| -------- | ------------------------------------------------------------------- |
| 定位     | 可复用的机制能力——纯函数/类型/常量/契约接口，谁用谁在上层实例化     |
| 放什么   | 数据结构与算法、契约接口定义、纯 metadata                           |
| 禁放什么 | 全局活实例、单例、服务定位器、对上层（L3+）的依赖                   |
| 可依赖   | L0、Qt::Core、同层内明确申明的库（见依赖矩阵）                      |
| 判定     | "换一个产品也还在"的逻辑才下沉到这里；只服务某个扩展包的实现留在 L4 |

各库定位：

| 库                                    | 定位                                                                                      |
| ------------------------------------- | ----------------------------------------------------------------------------------------- |
| `ps_base_browser`                     | 通用控件级底座（actionbar / compositebar / grid / iconRegistry），多包共用，零业务        |
| `ps_instantiation`                    | 按 id 注册/取用服务实例；只依赖 Qt Core，headless 可用                                    |
| `ps_commands`                         | 命令注册表与执行（不含 keybinding / contextkey，已按 VSCode 拆分）                        |
| `ps_contextkey`                       | `when` 表达式与三层作用域（`ContextKeyExpr`；`RawContextKey`）                            |
| `ps_keybinding`                       | 键位规范化/冲突/绑定（`KeybindingRegistry`，只依赖 Qt）                                   |
| `ps_theme`                            | 主题 token 纯色表（`ThemeTokens`，QColor 值类型，无 Widgets）                             |
| `ps_configuration`                    | 配置读写（扁平 `scope/key`，Application / Workspace / Resource 三种 scope）               |
| `ps_log`                              | 日志通道与级别                                                                            |
| `ps_product`                          | 产品 spec（窗口标题、关于页、默认布局等身份的唯一定义处）                                 |
| `ps_dataset` / `ps_recording`         | 数据集与仓库句柄、录制格式与后端（数据本体在 Rust kernel）                                |
| `ps_protocol` / `ps_parser`           | psproto 文档模型/编译/编解码；消息解析契约（`IMessageParser` / `ParserService` / SPI 头） |
| `ps_intent`                           | 意向类型与执行契约                                                                        |
| `ps_business_registry`                | 业务侧最小注册核 + 自注册助手                                                             |
| `ps_uischema` / `ps_uischema_widgets` | 字段契约树 + `SchemaEngine`；唯一 Qt 渲染器在 `uischema_widgets`                          |
| `fastplot` / `ps_arrow`               | 通用绘图能力库；Arrow 导入导出通道（纯转换，不碰 Qt GUI）                                 |

### L2（空缺）

原 core 过渡层已整体删除，目录不存在。**禁止重建"暂存层"**：判不清归属时按"依赖更低层能完成任务就放低层"处理。编号 L2 保留仅为避免历史引用断裂。

### L3 工作台契约与服务

落点 `minimal/workbench/common`、`minimal/workbench/browser/actions`、`minimal/workbench/services/*`、`minimal/platform/*_service`。

| 项       | 内容                                                                                                |
| -------- | --------------------------------------------------------------------------------------------------- |
| 定位     | 工作台契约（扩展能做什么）+ 服务实现（工作台替扩展做什么）                                          |
| 放什么   | access 接口、`vscode.*` 服务接口、贡献注册表与生命周期、命令/视图/编辑器/状态栏/配置/主题服务的实现 |
| 禁放什么 | 具体业务格式与业务面板、任何业务包的头文件                                                          |
| 可依赖   | L0、L1、Qt::Core（服务实现可带 Widgets 接口类型，但默认实现不得 new QWidget）                       |
| 判定     | "协调谁来做、按什么顺序做"属于这里；"做什么业务"属于 L4                                             |

`ps_workbench` 与 `ps_statusbar` 是**同一层内的互链**（INTERFACE 与 STATIC 相互引用），按 L3 统一处理，不构成倒挂。

### L4 `contrib/<包>`

| 项       | 内容                                                                                                 |
| -------- | ---------------------------------------------------------------------------------------------------- |
| 定位     | 业务扩展包——一个功能一个目录，器官（意图/事件）+ 专属视图物理聚合                                    |
| 放什么   | `ps_contrib_<x>`（headless，只链 Qt Core）+ `ps_contrib_<x>_gui`（Qt Widgets 部分），同目录两 target |
| 禁放什么 | 其他包的私有头与实现、外壳实现细节                                                                   |
| 可依赖   | L0–L3、**`ps_minimal`（唯一允许依赖的 L5 target，API 门面）**、Qt                                    |
| 禁依赖   | 其他包（同层横向硬线）、`ps_gui`/`ps_gui_theme` 等外壳实现、L6 入口                                  |
| 隔离     | 包间只经 L3 契约协作（视图/命令/配置声明走 `ContributesDoc`），不直接 include                        |

**API 门面裁定**：L4 → `ps_minimal` 是唯一合法的向上链接，与 VSCode"扩展依赖 `vscode` API、不链 workbench 实现"同构。除 `ps_minimal` 外，L4 不得链接任何 L5 target；`LayerContractGuard` 里这一条是显式例外，不是放宽。

### L5 外壳（`ps_gui` / `ps_gui_theme`）

| 项       | 内容                                                                                                                                               |
| -------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| 定位     | Widgets 外壳：Parts、Layout、Workbench 装配、内置贡献                                                                                              |
| 放什么   | MainWindow/Ribbon/Dock 容器、Part 与 Layout、视图容器模型、主题状态与图标渲染、内置 Settings/Files/Output/QuickAccess/Keybindings/Diagnostics 贡献 |
| 禁放什么 | 业务格式解析、业务对话框与领域面板、任何 `ps_contrib_*` 头文件与链接                                                                               |
| 可依赖   | L0–L3、L1 机制库、Qt Widgets/Gui/Core、SARibbon、Qt-ADS                                                                                            |
| 禁依赖   | L4 业务包（链接关，`WorkbenchLinkGuard` 硬拦）、L6 入口                                                                                            |

`ps_gui_theme` 单独成库（不是并进 `ps_gui`）：主题是被依赖的服务，扩展的专属视图也要取色；并进外壳库会让视图被迫链接整个外壳。

### L6 入口（`minimal/code`）

| 项       | 内容                                                                                                                                  |
| -------- | ------------------------------------------------------------------------------------------------------------------------------------- |
| 定位     | 进程组合根：创建唯一实例、装配工作台、启动                                                                                            |
| 放什么   | `gui_main.cpp`（`plotscope-minimal` / `plotscope`）、`cli_main.cpp` / `CliArgs` / `CliProcessMain`（`plotscope-minimal-cli`）         |
| 禁放什么 | 业务逻辑、格式分支、具体 UI 构建                                                                                                      |
| 可依赖   | 全部下层；`plotscope-minimal` 只链 `ps_minimal` + 外壳库，业务包一个都不许进闭包；`plotscope` 复用同一入口并链 `ps_contrib_scripting` |

## UI 归属与装载契约（扩展如何写 UI）

**素材物理聚合，编译期分离**：一个扩展的全部素材（headless 逻辑、专属面板、对话框、模型）放在自己的包里，靠 CMake 拆两个 target：

| target               | 内容                        | 链接面                                  |
| -------------------- | --------------------------- | --------------------------------------- |
| `ps_contrib_<x>`     | headless 部分，只链 Qt Core | CLI 与 GUI 都装载                       |
| `ps_contrib_<x>_gui` | Qt Widgets 部分             | 只被 GUI 侧链接，CLI 二进制里物理不存在 |

**扩展永不直接碰 MainWindow**，两条通道：

1. **声明式**：`contributes()` 返回 `ContributesDoc`（`commands` / `views` / `customEditors` / `configuration` / `colors` 等纯数据），装配期统一灌回注册表，零 Widgets 依赖。
2. **注册式**：视图/编辑器在扩展的呈现层 TU 里注册 provider，与声明同 TU 完成；运行期 `IViewsService::openView(viewId)` / `IEditorService::openEditor(viewType, ref)` 按声明落区创建。

**装载链**：`WorkbenchStarter` 调 `registerStandardBuiltinExtensions()` → `WorkbenchContributionsRegistry` 按 `LifecyclePhase` 实例化贡献（重复 id 拒绝，`disposeAll` 逆序）→ `ExtensionService::activateByEvent` 激活 → 服务创建视图/编辑器 → `Layout` 放置。

**禁止**：

- headless target 链 Qt Widgets、include 任何 `*_gui` 头
- 扩展直接 `new` 其他扩展的面板或持有窗口对象，把运行态藏进 Widget
- 业务面板放进外壳的 `workbench/contrib/`（那里只放与业务无关的内置贡献）

### when 可见条件

动作/面板/视图标题项的可见性用 `when` 串表达，**注册表只存字符串**，求值统一归 `ps_contextkey` 的 `ContextKeyExpr`。白名单语法：`!`、`&&`、`||`、括号；比较 `==` `!=` `<` `<=` `>` `>=`；集合 `in` / `not in`；正则 `=~`；未定义键求值为假，解析失败折成恒假并带 error。三层作用域（内层覆盖外层）：`Shell`（`region.active` 等）、`Panel`（`view.active` 等）、`View`（`selection.kind` 等）。

## 支撑目录

| 目录                                         | 定位          | 约束                                                                           |
| -------------------------------------------- | ------------- | ------------------------------------------------------------------------------ |
| `src/3rdparty/`                              | 第三方源码    | vendored（lua / saribbon / ads / nanoarrow）；不改内部实现，不向外扩散其头文件 |
| `src/contrib/dataset/common/dataset/kernel/` | Rust 数据平面 | 数据本体、LOD、缓存、算子；只经 `ps_kernel.h` 一个 C ABI 头进入，无 Qt         |
| `cmake/`                                     | 构建期守卫    | 只做静态可判定的边界检查；规则只加严不放宽                                     |
| `tests/`                                     | 测试 target   | 可依赖任意层做验证；不被任何生产 target 依赖                                   |
| `tools/`                                     | 开发/CI 脚本  | 构建、打包、preflight 门禁                                                     |

**遗留目录（不在任何层，禁止新增代码）**：`src/toolbox`（旧工具箱，70 个文件仍在版本库里）；其 `add_subdirectory` 只在 `PS_WORKBENCH_ONLY=OFF` 分支执行，而 OFF 当前被 `src/CMakeLists.txt` 的 `FATAL_ERROR` 直接拦住，所以这些代码不进任何构建、不进 ctest，也不是任何层的成员。清退单独立项，不在层归属讨论里处理。

**命名撞车的裁定**：`ps_parser`（精确名）是 L1 的协议解析契约库（`contrib/protocol/common/parser`）；`ps_parser_blf` / `ps_parser_mdf` / `ps_parser_rosbag2`（`^ps_parser_` 前缀）是遗留工具箱里的格式解析器，属业务、不属 L1。层守卫按这个口径归类，链接守卫也把 `^ps_parser_` 留在业务黑名单里——**链接关严于层号判定**：一个 target 即使被认领进某层，只要它在业务前缀集合里，照样不许进工作台闭包。

## 依赖矩阵（可依赖 = ✓，禁止 = ✗）

| from \ to | L0  |    L1    |    L3    |    L4    |       L5        | L6  |
| --------- | :-: | :------: | :------: | :------: | :-------------: | :-: |
| L1        |  ✓  | 同层受限 |    ✗     |    ✗     |        ✗        |  ✗  |
| L3        |  ✓  |    ✓     | 同层受限 |    ✗     |        ✗        |  ✗  |
| L4        |  ✓  |    ✓     |    ✓     |  ✗ 横向  | 仅 `ps_minimal` |  ✗  |
| L5        |  ✓  |    ✓     |    ✓     | ✗ 链接关 |        ✓        |  ✗  |
| L6        |  ✓  |    ✓     |    ✓     |    ✓     |        ✓        |  ✓  |

L1 同层依赖按库定位单向（`uischema_widgets` → `uischema`、`ps_recording` → `ps_dataset` 等），不允许反向；L3 同层只允许契约与实现之间的既定互链。

## 新增代码判定顺序

1. 纯值语义/契约、无状态？→ L0 `ps_foundation` 或对应 L1 契约库
2. 换一个产品也还在的可复用机制？→ L1 对应库（在哪个包目录下不影响层号）
3. 是工作台替扩展做的事（服务/契约/注册表）？→ L3
4. 是某个业务功能的一部分（器官 + 专属视图）？→ L4 该包的 `ps_contrib_<x>` / `ps_contrib_<x>_gui`
5. 是外壳装配、Part、内置贡献？→ L5
6. 是创建实例、装配启动、进程入口？→ L6

判不清时按"依赖更低层能完成任务就放低层"处理。**禁止重建 core 或任何"暂存层"。**

## 强制机制

1. **链接面守卫** `cmake/WorkbenchLinkGuard.cmake`：`ps_gui` 与 `plotscope-minimal` 的直接链接面 + 传递闭包都不许出现业务包（前缀 `ps_contrib_` / `ps_module_` / `ps_toolbox_` / `ps_parser_`）。每次 configure 打印链接面项数与闭包结论，不再有"空表通过"。
2. **层契约守卫** `cmake/LayerContractGuard.cmake`：按 `_ps_layer_of` 判 target 层号，跨层倒挂与 L4 同层横向一律 `FATAL_ERROR`；判定边数为 0 直接 FATAL；未认领层号的 target 列进 STATUS 清单（新 target 必须在此处认领或补映射）。判定顺序为"精确名 → L4 业务前缀 → L3 通配"，避免 `ps_contrib_xxx_service` 被 service 通配抢归 L3。
   守卫里另保留若干**已退役 target 名**（`ps_registry` / `ps_context` / `ps_host` / `ps_app` / `ps_widgets` / `ps_lua`）的层映射，只为拒绝回退，不在上表主列；新增代码不得再产生这些名字。
3. **架构守卫** `cmake/ArchitectureGuard.cmake`：`minimal/**` 零业务 include、`base/browser/ui` 零业务 include、`workbench/common/include` 只开接口、`contrib/**` 不许 include 外壳实现；另查业务对话框残留与退役概念。扫描文件数为 0 直接 FATAL。
4. **配套**：`cmake/LibBoundaryGuard.cmake` 查 libs 逃逸 include / 单例 / 上层依赖；正则不可靠的项（服务定位器取用、namespace 语义、业务逻辑渗透）靠 code review 与架构测试。
5. 守卫规则**只许加严，不许为绕过加豁免**；确需跨界的，先改本契约再改守卫，并在 PR 里给出反证（临时构造违规 → configure 必须红 → 回滚恢复绿）。
