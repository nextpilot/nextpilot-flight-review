# 扩展注册与贡献机制

`src/minimal` 只有三类功能单元，登记面与清单各不相同：

| 类别                   | 登记面                                                 | 清单                                                                          | 装载                                       |
| ---------------------- | ------------------------------------------------------ | ----------------------------------------------------------------------------- | ------------------------------------------ |
| Workbench Contribution | `registerWorkbenchContribution(id, descriptor, phase)` | 无                                                                            | 随产品目标链接，按 `LifecyclePhase` 实例化 |
| 官方内置 Extension     | `registerBuiltinExtension(description, factory)`       | `ExtensionDescription` + `contributes` + `activationEvents`                   | 随宿主编译 / 链接，不扫描                  |
| 第三方 Extension       | `registerExtension(description, factory)`              | `package.json` 的 `ExtensionDescription` + `contributes` + `activationEvents` | 运行时扫描、动态库加载                     |

## 1. Workbench Contribution

`src/plotscope/workbench/contrib` 的普通贡献走这一条：

- `registerWorkbenchContribution(id, descriptor, phase)`；进程级登记用 `registerWorkbenchContribution2(id, descriptor, phase)`。
- 没有 `ExtensionDescription`、`activationEvents`、`contributes` 集中清单。
- 声明面与 provider 都在 `initialize(InstantiationService&)` 里完成：`declare()` 声明 `commands` / `views` / `customEditors` / `configuration`，再注册 `CustomTextEditorProvider` / `IViewProvider`。
- `dispose()` 撤销自己注册的东西；工作台按注册逆序回收。
- id 是稳定身份，重复 id 拒绝登记并返回 false。

`src/plotscope/workbench/contrib/scripting` 是现行例子：静态登记 `core.scripting`，`initialize()` 声明 `script.lua` customEditor 并注册 provider。

## 2. 官方内置 Extension

`src/plotscope/toolbox` 的内置扩展走这一条，`src/minimal` 自带的 `core.workbench.shell` / `core.workbench` 也走这一条：

- `ExtensionService::registerBuiltinExtension(description, factory)` 登记；工厂返回 `IWorkbenchContribution`。
- `ExtensionDescription` 字段：

| 字段               | 含义                                               |
| ------------------ | -------------------------------------------------- |
| `identifier`       | 唯一主键，同时是 contributes 的 owner              |
| `name` / `version` | 显示名与版本                                       |
| `isBuiltin`        | 内置为 `true`                                      |
| `dependencies`     | 依赖的扩展 id，激活按拓扑排序                      |
| `activationEvents` | `"*"` / `"onStartupFinished"` / `"onCommand:<id>"` |
| `contributes`      | `ContributesDoc` 纯数据声明                        |

描述不含工厂；工厂只在登记 API 的第二个参数传入。`ExtensionService` 激活时调用 `bindContributedSurfaces()`，按 owner 挂 `contributes`，`initialize()` 不重复挂声明。

内置清单位于 `src/minimal/workbench/browser/workbench/BuiltinExtensions.cpp`。新增内置功能时只改对应清单，不在入口逐 feature 写注册。`core.*` / `app.*` 前缀只给内置扩展。

`src/plotscope/toolbox` 默认全量编译编入（`PS_WORKBENCH_ONLY=OFF`），提供格式声明层（FormatParser）与 SPI 解析器；`PS_WORKBENCH_ONLY=ON` 时跳过。装配按 `src/plotscope/toolbox/AGENTS.md` 的契约维护。

## 3. 第三方 Extension

外部扩展目录由 `--extensions-dir` 或 `PS_EXTENSIONS_DIR` 指定：

1. `ExtensionScanner` 读 `package.json`，校验 id、版本、`activationEvents`、`contributes`。
2. 合法项经 `ExtensionService::registerExtension` 登记为 `isBuiltin=false`。
3. native 扩展由 `NativeExtensionLoader` 加载动态库并提供工厂。
4. 激活按 `activationEvents` 与依赖拓扑执行；数据走 C ABI，贡献走 `IWorkbenchContribution`，UI 走 uischema。

`src/plugin` 是该类扩展的规划目录，当前尚未建立。

`--list-extensions` 打印扫描、校验、加载结果；`--contributions` 打印视图/自定义编辑器声明及 owner。

## 4. Extension 的 contributes 接到哪里

`IExtensionContributions`（对位基准 `platform/extensions/common/extensions.ts`）在 `src/minimal/workbench/services/extensions/common/extensionContributions.h`，由 `parseManifestContributes`（同目录 `.cpp`）解析 package.json 的 contributes 得到；`workbench/common/contributions.h` 只保留 `IWorkbenchContribution` / Registry 骨架。`ExtensionService` 激活时按字段绑定：

| contributes                   | 目标                                                          |
| ----------------------------- | ------------------------------------------------------------- |
| `commands` / `commandPalette` | `ICommandService` / 命令面板                                  |
| `menus`                       | `MenuRegistry`                                                |
| `viewsContainers` / `views`   | `ViewsRegistry`（容器/view 声明）                             |
| `statuses`                    | `IStatusbarService`                                           |
| `colors` / `themeTokens`      | `ThemeService`                                                |
| `configurations`              | `ConfigurationService`                                        |
| `customEditors`               | `EditorResolverService`（`registerEditor` / `resolveEditor`） |

绑定前先校验 owner 与 id 唯一性；冲突项记诊断并拒绝。撤销时按 owner 整批撤回，不留下悬空命令、菜单或视图。

Workbench Contribution 不使用这张表：它的声明面由 `initialize()` 自己 `declare()`，不经过 `ExtensionService` binder。

## 5. 示例

- `src/plotscope/workbench/contrib/examples/hello`：演示官方内置 Extension（`ExtensionDescription` + 工厂 + 命令/状态栏声明），不随 `plotscope-minimal` 链接。
- `src/plotscope/workbench/contrib/scripting`：演示普通 Workbench Contribution（无清单，`initialize()` 自己声明 customEditor 并注册 provider）。

## 6. 新增一个内置扩展包

默认全量编译（`PS_WORKBENCH_ONLY=OFF`）会编入 `src/plotscope/workbench/contrib` 与 `src/plotscope/toolbox` 的全部包，新增包默认随全量构建生效；工作台模式（`PS_WORKBENCH_ONLY=ON`）只编壳 + libs + 少量贡献，新包若不属于该最小闭包，用 `if(NOT PS_WORKBENCH_ONLY)` 包住其 `add_subdirectory`。一次接一个，接完跑绿再下一个：

1. 在 `src/CMakeLists.txt` 的对应分支加入该模块目录（全量分支必加；工作台分支按最小闭包需要决定）。
2. 把 target 接进产品组合根或扩展清单，用 `registerBuiltinExtension(description, factory)` 登记。
3. 若该包有依赖（`ps_uischema` 等只在全量模式编的机制库），确认链依赖只在 `NOT PS_WORKBENCH_ONLY` 分支引入。
4. 跑 `tools/psc/psc check --stage push`、该包测试、全量测试和 `plotscope --smoke`。
5. 代码不依赖旧装配层（`Pack` / `Intent` / `ExtensionRegistry` / `src/product`），按 `src/plotscope/workbench/contrib/AGENTS.md` / `src/plotscope/toolbox/AGENTS.md` 的契约写。
