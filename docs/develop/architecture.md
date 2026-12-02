# 架构概览

本文是当前 `plotscope-minimal` 的架构速览。目录与依赖规则以 [`src/LAYERS.md`](../../src/LAYERS.md) 为准，构建边界见[工作台与扩展边界](workbench-first.md)，物理布局见[src 目录](src-layout.md)。

## 分层

```text
src/minimal/
├── base/       不依赖平台的重用件：lifecycle、事件、Promise、URI、资源
├── platform/   可注入服务：instantiation、commands、contextkey、configuration、files、editor、product
├── workbench/  工作台：Workbench/WorkbenchStarter、Parts、Views、Editor、Extensions、contrib
└── code/       产品入口：gui_main（GUI）与 cli_main（CLI）
```

依赖方向只有 `code → workbench → platform → base`，同层不反向依赖。`platform` 不 include `workbench`，`workbench` 不 include `code`。构建期由 `tools/ci/check-workbench-guard.py` 与 `cmake/LayerContractGuard.cmake` 检查。

`src/contrib`、`src/toolbox` 是旧业务树，不参与当前 `PS_WORKBENCH_ONLY=ON` 构建。接回某个扩展时按[工作台与扩展边界](workbench-first.md)逐项改造，不恢复旧装配层。

## 核心抽象

| 抽象                               | 定义               | 关键约定                                                                             |
| ---------------------------------- | ------------------ | ------------------------------------------------------------------------------------ |
| `InstantiationService`             | 服务容器与作用域树 | 注册用 `ServiceIdentifier<T>`；取服务只走 `accessor().get(id)`，不提供字符串 locator |
| `ServiceCollection`                | 子作用域服务集合   | child 覆盖父，撤销后回退；owner 倒序撤销                                             |
| `ICommandService` / `MenuRegistry` | 命令执行与菜单声明 | 命令 id 稳定；菜单项带 `when` 与 `group`，不另立 provider                            |
| `IContextKeyService`               | `when` 求值        | 作用域固定 Shell/Panel/View 三层加 overlay                                           |
| `IConfigurationService`            | 配置读写与变更通知 | 属性元数据扁平声明；user/workspace scope，壳负责持久化                               |
| `IEditorProvider` + `ResourceRef`  | 中央区编辑器接入   | 按 `viewType` 注册 provider；输入是 `ResourceRef`，不是裸路径                        |
| `ExtensionDescription`             | 扩展清单           | id、版本、`contributes`；内置与外部扩展同一形状                                      |
| `IExtensionService`                | 扩展激活与查询     | `WorkbenchStarter` 登记，激活后把 contributes 接入工作台                             |

## 启动与数据流

```text
gui_main
  └─ WorkbenchStarter
       ├─ 注册内置扩展（core.workbench.shell、files、settings、output、diagnostics…）
       ├─ 扫描 --extensions-dir 的外部扩展
       └─ ExtensionService 激活
            ├─ contributes.commands  → CommandRegistry
            ├─ contributes.menus     → MenuRegistry
            ├─ contributes.views     → ViewsRegistry（声明）/ ViewProviderRegistry（工厂）
            ├─ contributes.editors   → EditorResolverService / EditorService
            └─ contributes.configuration → ConfigurationService
  └─ Workbench
       ├─ Layout（ADS）与 Parts：Titlebar/Activitybar/Sidebar/Panel/Editor/Statusbar
       ├─ 命令面板与快速访问
       └─ 设置编辑器（Settings editor 页签）
```

编辑器打开链路：视图或命令产生 `ResourceRef` → `EditorService` 按 `viewType` 找 `IEditorProvider` → provider 建编辑器并挂到 `EditorPart`。工作台不知道业务文档类型。

设置链路：owner 只声明 configuration 属性；壳的 `ConfigurationService` 合并默认值、用户值与 workspace 值并落盘；`SettingsEditorProvider` 只渲染和写回，不持产品策略。

## 工作台边界

- 壳只做工作台：区域、页签、命令、通知、设置宿主、编辑器宿主。
- 内置能力放 `src/minimal/workbench/contrib`：`files`、`settings`、`quickaccess`、`keybindings`、`output`、`diagnostics`。
- 业务模块不进壳。`check-workbench-guard.py` 禁止 `src/minimal` include 业务扩展头、出现业务模块 id 或业务 op 分派表。
- `ProductConfiguration` 只描述产品身份与默认布局；`PanelReferenceValidator` 校验默认面板引用的 view id。

## 扩展装配

内置扩展与外部扩展都走 `ExtensionDescription`：

1. `WorkbenchStarter::registerBuiltinExtension` 登记内置清单。
2. `WorkbenchStarter` 扫描 `--extensions-dir` 下的 `package.json`，生成外部清单。
3. 依赖满足后 `ExtensionService` 激活；激活失败只影响该扩展。
4. contributes 按类型接入 `CommandRegistry`、`MenuRegistry`、`ViewRegistry`、`EditorService`、`ConfigurationService`。

注册细节见[扩展注册与贡献机制](extension-registration.md)。

## 编辑器

内置文本编辑器只做查看、修改与保存：不做 LSP、补全、符号表与代码折叠。

- `AbstractTextEditor` 只管编辑视图与编辑器动作；`TextFileEditor` 继承它，补载入、保存与脏态。
- 高亮按扩展名选规则集，颜色经 `TokenTheme` 映射到 `ThemeTokens`，代码不写死色值。
- 主题切换经 `IThemeService.onDidChangeTheme` 推给编辑器，重刷当前行与括号底色。

## 命令面板

命令面板对位 VSCode Quick Access：同一面板按输入首字符分派 `QuickAccessProvider`，候选统一模糊打分与排序。前缀 provider 与命令来源都走 `MenuRegistry` / `CommandRegistry`，不另建业务通道。
