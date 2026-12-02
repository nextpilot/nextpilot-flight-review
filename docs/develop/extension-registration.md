# 扩展注册与贡献机制

`src/minimal` 的扩展只有一条链路：`ExtensionDescription` 描述静态数据，`WorkbenchStarter` 登记，`ExtensionService` 激活并把 `contributes` 接到工作台服务面。

## 1. 扩展描述

`ExtensionDescription` 在 `src/minimal/workbench/services/extensions/common/ExtensionDescription.h`：

| 字段               | 含义                                               |
| ------------------ | -------------------------------------------------- |
| `identifier`       | 唯一主键，同时是 contributes 的 owner              |
| `name` / `version` | 显示名与版本                                       |
| `isBuiltin`        | 内置为 `true`，外部扫描为 `false`                  |
| `dependencies`     | 依赖的扩展 id，激活按拓扑排序                      |
| `activationEvents` | `"*"` / `"onStartupFinished"` / `"onCommand:<id>"` |
| `contributes`      | `ContributesDoc` 纯数据声明                        |

描述不含工厂。工厂只在登记 API 的第二个参数传入；纯声明扩展可以传空工厂。

## 2. 内置扩展

内置清单位于 `src/minimal/workbench/browser/workbench/BuiltinExtensions.cpp`：

- `core.workbench.shell`：壳贡献、Ribbon 页/组、diagnostics Activity。
- `core.workbench`：内置视图声明。
- Settings 由 `registerSettingsContribution` 自包含登记，不走纯声明扩展。

新增内置功能时，用 `WorkbenchStarter::registerBuiltinExtension(description, factory)` 登记；工厂返回 `IWorkbenchContribution`。多个内置功能可以只改对应清单，不在入口逐 feature 写注册。

保留前缀 `core.*` / `app.*` 只给内置扩展；外部扩展使用这两个前缀会被拒绝。

## 3. 外部扩展

外部扩展目录由 `--extensions-dir` 或 `PS_EXTENSIONS_DIR` 指定。启动时：

1. `ExtensionScanner` 读 `package.json`，校验 id、版本、`activationEvents`、`contributes`。
2. 合法项经 `WorkbenchStarter::registerExtension` 登记为 `isBuiltin=false`。
3. native 扩展由 `NativeExtensionLoader` 加载动态库并提供工厂。
4. 激活按 `activationEvents` 与依赖拓扑执行。

`--list-extensions` 打印扫描、校验、加载结果；`--contributions` 打印视图/自定义编辑器声明及 owner。

## 4. contributes 接到哪里

`ContributesDoc` 在 `src/minimal/workbench/common/contributions/ContributionParser.h`。`ExtensionService` 激活时按字段绑定：

| contributes                   | 目标                                                          |
| ----------------------------- | ------------------------------------------------------------- |
| `commands` / `commandPalette` | `ICommandService` / 命令面板                                  |
| `menus`                       | `MenuRegistry`                                                |
| `viewsContainers` / `views`   | `ViewsRegistry`（容器/view 声明）                             |
| `statuses`                    | `IStatusbarService`                                           |
| `colors` / `themeTokens`      | `ThemeManager`                                                |
| `configurations`              | `MinimalConfigurationService`                                 |
| `customEditors`               | `EditorResolverService`（`registerEditor` / `resolveEditor`） |

绑定前先校验 owner 与 id 唯一性；冲突项记诊断并拒绝。撤销时按 owner 整批撤回，不留下悬空命令、菜单或视图。

## 5. 示例

`src/contrib/examples/hello` 是当前可构建的示例扩展库：只依赖 `ps_minimal` 公开面，演示 `ExtensionDescription`、工厂与命令/状态栏声明。它不随 `plotscope-minimal` 链接，作为接入外部扩展或内置扩展的模板。
