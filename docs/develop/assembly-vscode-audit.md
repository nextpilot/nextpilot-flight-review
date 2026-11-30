# src/product/assembly 审计（对位 src/code）

审计对象：`src/product/assembly/`。参照：`origin/feat/m5-shell-first:src/code/` 的入口/组合根分层。
结论：**assembly 不是“再补几个接口”能修好的；它的地基（`AppContext`、旧 Intent 处理器、
`SettingsStore`）已经在 minimal 重构中删除。必须按组合根重写，不能继续在旧类上打补丁。**

## 一、src/code 能参考什么、不能参考什么

`src/code/` 的组织价值只在“一个共享组合根 + 多个入口面”：

```text
core/App.*                         进程级组合根
node/cli_main.cpp                  headless 入口（VSCode node 面对位）
electron-browser/workbench/…       GUI 入口（VSCode electron-browser 面对位）
mcp/ cli/ diag/                    共享协议/格式化/诊断
```

但 `src/code/core/App.*` 本身仍是旧 `AppContext` 组合根（构造 AppContext、注册系统 Intent handler、
驱动 Workbench）。**只能照搬“目录职责 + 入口平级”，不能照抄类结构。**

当前 `src/product/` 其实已经有同样的入口面：`minimal/`、`node/`、`electron-browser/`、`mcp/`、`diag/`。
缺的是新的 `core/App`：不再持有 `AppContext`，而是持有 `Workbench` + `InstantiationService` + 扩展服务。

## 二、assembly 当前的硬伤

| 位置                                          | 问题                                                                                                              |
| --------------------------------------------- | ----------------------------------------------------------------------------------------------------------------- |
| `WorkbenchAdapters.h` / `WorkbenchServices.*` | 以 `ctx::AppContext &` 为构造入参，持有 `PanelsServiceAdapter` / `FormatHintsAdapter` / `RibbonServiceAdapter`    |
| `ExtensionService.h/.cpp`                     | include `AppContext.h`，`ContributionsInstaller` 从 `appCtx.registryTree()` 取 `ExtensionRegistry`                |
| `DialogLaunch.h`                              | 仍以 `AppContext + IIntentExecutor` 为入参                                                                        |
| `WorkbenchCommandHandler`                     | 已改为 `ICommands::Handler`（本轮），但 `WorkbenchServices` 仍从 appCtx 取 settings                               |
| `ps_assembly` CMake                           | 已去掉 `ps_context`、`ps_command` → `ps_commands`；但源码仍在 include 不存在的 `AppContext.h` / `SettingsStore.h` |
| `src/product/core/App.*`                      | 同样 include `AppContext.h`、`Intent.h`、`RegistryTree.h`，已不可编译                                             |

**事实：`find src -name AppContext.h` 为空，`SettingsStore.h` 也为空。** 因此 assembly 与 core 当前都是
“留在树上的旧实现”，不是“差一个 include”。

## 三、本轮已做的减负

1. 删除已无对位的三个 adapter：`PanelsServiceAdapter`（标题动作已由 `ViewRegistry` + `MenuRegistry` 的
   `viewTitle` 菜单承接）、`RibbonServiceAdapter`（`RibbonPart` 已直读 `IExtensionService::getExtensions()`）、
   `FormatHintsAdapter`（`IFormatHints` 已删除）。
2. `WorkbenchCommandHandler` 从 `IIntentHandler` 改为普通 `ICommands::Handler`；`WorkbenchServices` 用
   `commands.registerCommand("workbench.action.openSettings", …)` 注册，不再建系统 handler 表。
3. `ExtensionService` 的贡献命令执行体同样去掉 `IIntentHandler`，改为按命令 id 注册 handler；
   `unbind` 同步 `unregisterCommand`。
4. 命名空间修正：`plotscope::command` → `plotscope::commands`，include `command/*` → `commands/*`。
5. `ps_assembly` 链接清单去掉已删除的 `ps_context`，`ps_command` 改 `ps_commands`，补 `ps_product`。

这些只让 assembly“少引用几个已删除的接口”，**不代表可编译**。

## 四、重写方案（建议按此顺序）

### 第 1 步：新组合根 `src/product/core/App`

对齐 VSCode `workbench.ts` 的职责，只做四件事：

1. 构造 `InstantiationService`；
2. 构造 `gui::Workbench window(productConfig, settingsPath)`；
3. 构造 `ExtensionService`（扩展激活/停用），把它作为 `IExtensionService` 传给 `Workbench::build()`；
4. 注册工作台内置命令 + 产品级服务（`vscode.commands` / `vscode.workspace` / `vscode.window` / readback）。

不再有 `AppContext`、`registryTree()`、`IIntentExecutor`、系统 handler 表。

### 第 2 步：assembly 只留两类东西

- **扩展宿主**：`ExtensionService` + `ContributionsInstaller`，输入是 `ExtensionRegistry&`、`ViewRegistry&`、
  `MenuRegistry&`、`ICommands&`，不再是 `AppContext`。
- **内置编辑器/视图**：`BuiltinTextEditorProvider`、`BuiltinSettingsEditorProvider`、`BuiltinWorkbenchViews`；
  这三块本身不依赖 AppContext，只需把 include 从 `WorkbenchAdapters.h` 拆到各自头。

业务适配器（dataset/source/ingest/playback/script/workspace/config/theme）拆成
`src/product/assembly/adapters/`，每个 adapter 的构造入参改成它真正需要的那个 registry/service，
由新 `App` 逐项注入。

### 第 3 步：入口

- `src/product/minimal/minimal_main.cpp` 保持现状（只建空 Workbench）。
- `src/product/electron-browser/workbench/workbench_main.cpp` 改为 `ProductApp app; app.run()`。
- `src/product/node/cli_main.cpp` 保留 headless，不链 Widgets。
- `src/product/CMakeLists.txt` 恢复 `add_subdirectory(core)` / `assembly`，`PS_WORKBENCH_ONLY=OFF` 才进。

### 第 4 步：删旧

新 `App` 编译通过后，删除 `src/product/core/App.{h,cpp}` 中的旧 `AppContext` 成员、`DialogLaunch`、
`WorkbenchAdapters` 里所有 `ctx::` 引用；`ps_context` 不再出现在任何 CMake。

## 五、验收

```bash
# 最小壳（当前可过）
RUSTUP_TOOLCHAIN=stable CARGO_NET_OFFLINE=true cmake -S . -B build-minimal -G Ninja \
  -DPS_WORKBENCH_ONLY=ON -DPS_BUILD_TESTS=OFF
RUSTUP_TOOLCHAIN=stable CARGO_NET_OFFLINE=true cmake --build build-minimal -j8
QT_QPA_PLATFORM=offscreen ./build-minimal/src/product/minimal/plotscope-minimal --smoke

# 完整产品（重写完成后才要求）
RUSTUP_TOOLCHAIN=stable CARGO_NET_OFFLINE=true cmake -S . -B build-full -G Ninja -DPS_WORKBENCH_ONLY=OFF
RUSTUP_TOOLCHAIN=stable CARGO_NET_OFFLINE=true cmake --build build-full -j8
```

当前完整产品仍不可编译；在 `AppContext.h` / `SettingsStore.h` 恢复或替换之前，不应把 assembly 接回主构建。
