# 扩展注册与贡献机制

`src/minimal` 只有三类功能单元，登记面与清单各不相同：

| 类别                   | 登记面                                                 | 清单                                                                          | 装载                                       |
| ---------------------- | ------------------------------------------------------ | ----------------------------------------------------------------------------- | ------------------------------------------ |
| Workbench Contribution | `registerWorkbenchContribution(id, descriptor, phase)` | 无                                                                            | 随产品目标链接，按 `LifecyclePhase` 实例化 |
| 官方内置 Extension     | `registerBuiltinExtension(description, factory)`       | `ExtensionDescription` + `contributes` + `activationEvents`                   | 随宿主编译 / 链接，不扫描                  |
| 第三方 Extension       | `registerExtension(description, factory)`              | `package.json` 的 `ExtensionDescription` + `contributes` + `activationEvents` | 运行时扫描、动态库加载                     |

## 1. Workbench Contribution

`src/contrib` 的普通贡献走这一条：

- `registerWorkbenchContribution(id, descriptor, phase)`；进程级登记用 `registerWorkbenchContribution2(id, descriptor, phase)`。
- 没有 `ExtensionDescription`、`activationEvents`、`contributes` 集中清单。
- 声明面与 provider 都在 `initialize(InstantiationService&)` 里完成：`declare()` 声明 `commands` / `views` / `customEditors` / `configuration`，再注册 `IEditorProvider` / `IViewProvider`。
- `dispose()` 撤销自己注册的东西；工作台按注册逆序回收。
- id 是稳定身份，重复 id 拒绝登记并返回 false。

`src/contrib/scripting` 是现行例子：静态登记 `core.scripting`，`initialize()` 声明 `script.lua` customEditor 并注册 provider。

## 2. 官方内置 Extension

`src/toolbox` 的内置扩展走这一条，`src/minimal` 自带的 `core.workbench.shell` / `core.workbench` 也走这一条：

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

当前 `src/toolbox` 是 legacy：`PS_WORKBENCH_ONLY=ON` 时跳过构建，禁止新增代码；接回时按 `src/toolbox/AGENTS.md` 逐个改造。

## 3. 第三方 Extension

外部扩展目录由 `--extensions-dir` 或 `PS_EXTENSIONS_DIR` 指定：

1. `ExtensionScanner` 读 `package.json`，校验 id、版本、`activationEvents`、`contributes`。
2. 合法项经 `ExtensionService::registerExtension` 登记为 `isBuiltin=false`。
3. native 扩展由 `NativeExtensionLoader` 加载动态库并提供工厂。
4. 激活按 `activationEvents` 与依赖拓扑执行；数据走 C ABI，贡献走 `IWorkbenchContribution`，UI 走 uischema。

`src/plugin` 是该类扩展的规划目录，当前尚未建立。

`--list-extensions` 打印扫描、校验、加载结果；`--contributions` 打印视图/自定义编辑器声明及 owner。

## 4. Extension 的 contributes 接到哪里

`ContributesDoc` 在 `src/minimal/workbench/common/contributions/ContributionParser.h`。`ExtensionService` 激活时按字段绑定：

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

- `src/contrib/examples/hello`：演示官方内置 Extension（`ExtensionDescription` + 工厂 + 命令/状态栏声明），不随 `plotscope-minimal` 链接。
- `src/contrib/scripting`：演示普通 Workbench Contribution（无清单，`initialize()` 自己声明 customEditor 并注册 provider）。

## 6. 接回一个 legacy 包

一次只接一个，接完跑绿再下一个：

1. 从 `src/CMakeLists.txt` 的跳过段移出该模块目录。
2. 把 target 接进产品组合根或扩展清单。
3. 去掉测试块外层的 `if(NOT PS_WORKBENCH_ONLY)`。
4. 跑 `tools/ci/preflightcheck.py`、该包测试、工作台测试和 `plotscope-minimal --smoke`。
5. 旧代码如果依赖已删除的 `src/product` 头，按 `src/contrib/AGENTS.md` / `src/toolbox/AGENTS.md` 改造，不恢复旧装配层。
