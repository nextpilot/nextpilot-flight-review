# 架构

本文只说明当前可构建系统的结构和边界，不写设计史。新增功能的接入步骤见[扩展注册与贡献机制](extension-registration.md)；完整目录归属、依赖矩阵和设计决策见[架构设计记录](../design/architecture-design.md)。

## 目录

```text
src/
├── minimal/           通用最小工作台，可独立发布
│   ├── base/          通用基础设施
│   ├── platform/      平台服务（commands/configuration/instantiation/workspace/…）
│   ├── workbench/     Workbench、Parts、Layout、工作台服务与内置贡献
│   └── code/          GUI 与 CLI 入口
├── contrib/           Workbench Contribution；当前只编 scripting 与 examples/hello
├── toolbox/           官方内置 Extension（legacy，当前不进构建）
├── plugin/            第三方 Extension（规划，尚未建立）
└── 3rdparty/          vendored 第三方源码
```

`src/minimal` 不认识 PlotScope 业务，不 include 业务头，可整目录复用于其他应用。业务只能通过 Contribution 或 Extension 接入。

## 依赖

`src/minimal` 内部只允许 `code → workbench → platform → base` 向下依赖。`src/contrib` 作为 L4 功能单元只直接链 `ps_minimal` 公开面，不链 `ps_gui`，包与包之间不互相 include 或链接。`src/toolbox` 与 `src/plugin` 按 Extension 契约接入，不反向依赖壳内部。

分层编号、每个目录的归属和完整依赖矩阵不在这里展开。机器规则只有 `tools/ci/architecture_contract.py` 一份，configure 与 `tools/ci/check-architecture-contract.py` 都从它取数。

## 启动与数据流

```text
gui_main
  └─ WorkbenchStarter
       ├─ 登记内置 Extension 与 Workbench Contribution
       ├─ 扫描 --extensions-dir 的外部 Extension
       └─ ExtensionService 激活并绑定 contributes
  └─ Workbench
       ├─ Layout（ADS）与 Parts
       ├─ 命令面板与快速访问
       └─ 设置编辑器
```

编辑器打开链路：视图或命令产生 `ResourceRef` → `EditorService` 按 `viewType` 找 `IEditorProvider` → provider 建编辑器并挂到 `EditorPart`。工作台不认业务文档类型。

设置链路：owner 只声明 configuration 属性；`ConfigurationService` 合并默认值、用户值和 workspace 值并落盘；`SettingsEditorProvider` 只渲染和写回，不持有产品策略。

## 三类功能单元

| 类别                   | 登记                            | 清单                                                        | 位置                                         |
| ---------------------- | ------------------------------- | ----------------------------------------------------------- | -------------------------------------------- |
| Workbench Contribution | `registerWorkbenchContribution` | 无                                                          | `src/contrib/<包>`                           |
| 官方内置 Extension     | `registerBuiltinExtension`      | `ExtensionDescription` + `contributes` + `activationEvents` | `src/toolbox/<领域>`、`src/minimal` 自带功能 |
| 第三方 Extension       | `registerExtension`             | `package.json` + 动态库                                     | `src/plugin/<id>`，规划中                    |

三类不混用。具体声明面、生命周期和 `contributes` 绑定表见[扩展注册与贡献机制](extension-registration.md)。

## 核心约定

- **命令**：命令 id 稳定，声明走 `CommandRegistry` / `MenuRegistry`，不另立 provider。
- **配置**：属性元数据扁平声明，user/workspace scope 由壳持久化，owner 不直接写文件。
- **编辑器**：中央区按 `IEditorProvider` + `ResourceRef` 接入；内置文本编辑器只做查看、修改、保存，不做 LSP、补全、符号表。
- **产品身份**：只来自 `ProductConfiguration`；壳内无产品常量、无产品分支。
- **可见性**：`when` 表达式固定在 Shell / Panel / View 三层，另加 overlay。

## 当前构建

`PS_WORKBENCH_ONLY=ON` 是唯一支持的构建面：编 `src/minimal`、`src/contrib/scripting` 和 `src/contrib/examples/hello`，跳过其余业务包与 `src/toolbox`。`plotscope-minimal` 的链接闭包零 `ps_contrib_*`；`plotscope` 复用同一入口，只多链 `ps_contrib_scripting`。
