# 架构概览

本文是当前 `plotscope-minimal` 的架构速览。目录与依赖规则以 [架构设计记录 §11](architecture-design.md#11-目录归属与层契约) 为准，扩展类别见 [src/readme.md](../../src/readme.md)，构建边界见[工作台与扩展边界](workbench-first.md)，物理布局见[src 目录](src-layout.md)。

VSCode 参考基线固定为 `1.148.0`（commit `661626d0e72f97806550790a98fb87116c9db825`）。宿主是 Qt/C++，不引入 Node / Electron；ADS 与 SARibbon 保持现状。

完整设计记录见 [架构设计记录](architecture-design.md)。

## 分层

```text
src/minimal/
├── base/       不依赖平台的重用件：lifecycle、事件、Promise、URI、资源
├── platform/   可注入服务：instantiation、commands、contextkey、configuration、files、editor、product
├── workbench/  工作台：Workbench/WorkbenchStarter、Parts、Views、Editor、Extensions、contrib
└── code/       产品入口：gui_main（GUI）与 cli_main（CLI）
```

依赖方向只有 `code → workbench → platform → base`，同层不反向依赖。`platform` 不 include `workbench`，`workbench` 不 include `code`。构建期由 `tools/ci/check-architecture-contract.py`、`cmake/ArchitectureContractGuard.cmake` 与 `cmake/LayerContractGuard.cmake` 检查；规则数据只有 `tools/ci/architecture_contract.py` 一份。

`src/contrib` 是 Workbench Contribution 层，当前只编 `scripting` 与 `examples/hello`；其余业务包与 `src/toolbox` 是 legacy，`PS_WORKBENCH_ONLY=ON` 时跳过构建。接回时按 [`src/contrib/AGENTS.md`](../../src/contrib/AGENTS.md) / [`src/toolbox/AGENTS.md`](../../src/toolbox/AGENTS.md) 的契约逐个改造，不恢复旧装配层。`src/plugin` 尚未建立。

## 核心抽象

| 抽象                               | 定义               | 关键约定                                                                             |
| ---------------------------------- | ------------------ | ------------------------------------------------------------------------------------ |
| `InstantiationService`             | 服务容器与作用域树 | 注册用 `ServiceIdentifier<T>`；取服务只走 `accessor().get(id)`，不提供字符串 locator |
| `ServiceCollection`                | 子作用域服务集合   | child 覆盖父，撤销后回退；owner 倒序撤销                                             |
| `ICommandService` / `MenuRegistry` | 命令执行与菜单声明 | 命令 id 稳定；菜单项带 `when` 与 `group`，不另立 provider                            |
| `IContextKeyService`               | `when` 求值        | 作用域固定 Shell/Panel/View 三层加 overlay                                           |
| `IConfigurationService`            | 配置读写与变更通知 | 属性元数据扁平声明；user/workspace scope，壳负责持久化                               |
| `IEditorProvider` + `ResourceRef`  | 中央区编辑器接入   | 按 `viewType` 注册 provider；输入是 `ResourceRef`，不是裸路径                        |
| `ExtensionDescription`             | 扩展清单           | 仅官方内置 / 第三方 Extension 使用；id、版本、`contributes`、`activationEvents`      |
| `IWorkbenchContribution`           | 工作台贡献         | Workbench Contribution 无扩展清单，`initialize()` 自己声明并注册 provider            |
| `IExtensionService`                | 扩展激活与查询     | `WorkbenchStarter` 登记，激活后把 contributes 接入工作台                             |

## 启动与数据流

```text
gui_main
  └─ WorkbenchStarter
       ├─ 登记内置 Extension 与 Workbench Contribution
       ├─ 扫描 --extensions-dir 的外部 Extension
       └─ ExtensionService 激活（仅 Extension）
            ├─ contributes.commands  → CommandRegistry
            ├─ contributes.menus     → MenuRegistry
            ├─ contributes.views     → ViewsRegistry（声明）/ ViewProviderRegistry（工厂）
            ├─ contributes.customEditors → EditorResolverService / EditorService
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
- 业务模块不进壳。`check-architecture-contract.py` 禁止 `src/minimal` include 业务扩展头、出现业务模块 id 或业务 op 分派表。
- `ProductConfiguration` 只描述产品身份与默认布局；`PanelReferenceValidator` 校验默认面板引用的 view id。

## 功能单元装配

三类功能单元不混用：

1. **Workbench Contribution**（`src/contrib`）：`registerWorkbenchContribution(id, descriptor, phase)`；没有 `ExtensionDescription` / `activationEvents` / `contributes`；`initialize()` 自己 `declare()` 并注册 provider，随产品目标链接。
2. **官方内置 Extension**（`src/toolbox`）：`registerBuiltinExtension(description, factory)`；有 `ExtensionDescription` + `contributes` + `activationEvents`，随宿主编译 / 链接，不扫描。
3. **第三方 Extension**（`src/plugin`，规划）：`registerExtension(description, factory)`；`package.json` 扫描、动态库加载；数据走 C ABI，UI 走 uischema。

`src/minimal` 自带功能也按两类分：`core.workbench.shell` / `core.workbench` 是内置 Extension；`core.settings` / `core.workbench.files` 是 Contribution。

注册细节见[扩展注册与贡献机制](extension-registration.md)。

## 编辑器

内置文本编辑器只做查看、修改与保存：不做 LSP、补全、符号表与代码折叠。

- `AbstractTextEditor` 只管编辑视图与编辑器动作；`TextFileEditor` 继承它，补载入、保存与脏态。
- 高亮按扩展名选规则集，颜色经 `TokenTheme` 映射到 `ThemeTokens`，代码不写死色值。
- 主题切换经 `IThemeService.onDidChangeTheme` 推给编辑器，重刷当前行与括号底色。

## 命令面板

命令面板对位 VSCode Quick Access：同一面板按输入首字符分派 `QuickAccessProvider`，候选统一模糊打分与排序。前缀 provider 与命令来源都走 `MenuRegistry` / `CommandRegistry`，不另建业务通道。
