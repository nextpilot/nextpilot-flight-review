# 模块接入：按 VSCode 工作台模型

## 一句话

`src/minimal` 只留 VSCode 的 `base / platform / workbench` 三层通用工作台。业务按三类接入：Workbench Contribution、官方内置 Extension、第三方 Extension。三类都不许 include 壳的私有实现；Contribution 只链 `ps_minimal` 公开面。

## 三层边界

| 层        | 路径                    | 允许认识                                                                       |
| --------- | ----------------------- | ------------------------------------------------------------------------------ |
| base      | `src/minimal/base`      | 纯 Qt/STL，不认识 platform/workbench                                           |
| platform  | `src/minimal/platform`  | 服务与注册机制（commands/configuration/actions/extensions/product/theme/log…） |
| workbench | `src/minimal/workbench` | 壳：Workbench、parts、services、内置 contrib                                   |
| contrib   | `src/contrib/<module>`  | Workbench Contribution；只通过 `ps_minimal` 公开服务面接入                     |

`src/minimal` 是可独立发布、可复用于其他应用的通用工作台，可以整目录拷走；裸壳仍能独立编译、启动、冒烟。

## 三类接入

| 类别                   | 清单                                                        | 登记                                                   | 当前位置                       |
| ---------------------- | ----------------------------------------------------------- | ------------------------------------------------------ | ------------------------------ |
| Workbench Contribution | 无                                                          | `registerWorkbenchContribution(id, descriptor, phase)` | `src/contrib/<module>`         |
| 官方内置 Extension     | `ExtensionDescription` + `contributes` + `activationEvents` | `registerBuiltinExtension(description, factory)`       | `src/toolbox/<领域>`（legacy） |
| 第三方 Extension       | `package.json` 的 `ExtensionDescription`                    | `registerExtension(description, factory)` + 扫描       | `src/plugin/<id>`（规划）      |

### Workbench Contribution

`src/contrib` 的普通模块走这一条，没有 `contributes` 集中清单：

```cpp
void ScriptingContribution::initialize(InstantiationService &services)
{
    m_commands = services.accessor().get(workbench::kCommandServiceId);
    m_views = services.accessor().get(workbench::kViewRegistryServiceId);

    ContributesDoc doc;
    // 声明 customEditors / commands / views / configuration
    m_views->declare(doc, "core.scripting");

    m_editorProvider = m_views->registerEditorProvider("script.lua", provider, "core.scripting");
}

void ScriptingContribution::dispose()
{
    m_editorProvider.reset();
    m_views->undeclare("core.scripting");
}
```

- 进程级登记用 `registerWorkbenchContribution2(id, descriptor, phase)`。
- id 是稳定身份，重复 id 拒绝登记。
- `dispose()` 必须撤销自己注册的全部东西；工作台按注册逆序回收。

### 官方内置 Extension

`src/toolbox` 用 `ExtensionDescription` + `registerBuiltinExtension(description, factory)`：

- `isBuiltin=true`，随宿主编译 / 链接，不扫描。
- `ExtensionService` 激活时按 owner 绑定 `contributes`，`initialize()` 不重复挂声明。
- 当前 `src/toolbox` 是 legacy，`PS_WORKBENCH_ONLY=ON` 时不进构建，禁止新增代码。

### 第三方 Extension

`src/plugin`（规划）用 `package.json` + `registerExtension(description, factory)`：

- 运行时扫描、动态库加载。
- 数据走 C ABI，贡献走 `IWorkbenchContribution`，UI 走 uischema。
- 不使用 `core.*` / `app.*` 扩展 id。

## 禁止项

- 模块 A `#include` 模块 B 的头；跨模块只走命令/服务。
- 模块直接 `new QAction`、直接改 `QMenuBar`、直接写 `QSettings`；这些归壳。
- 模块在 `minimal` 里留任何业务类（`AppContext`、`xxxHub`、`RegistryTree`、`Selection` 都不行）。
- 模块链接另一个模块的 target；只链 `ps_minimal`（`PRIVATE`）。
- 壳 include `contrib/` 或任何业务头；`tools/ci/check-architecture-contract.py` 按契约硬拦。

## 当前落地状态

- `AppContext` 已删除；`MainWindow` 已并入唯一 `Workbench`。
- `platform/intent`、`uischema`、业务对象树 `RegistryTree` 已迁出壳。
- `ProductConfiguration` 归 `platform/product`（VSCode `platform/product` 对位）。
- 组合根由 `WorkbenchStarter` 持有：根服务容器、命令层、菜单表、贡献注册表、扩展运行时。
- `WorkbenchStarter::startup()` 是唯一启动入口；产品入口只保留产品身份与扩展清单。
- `WorkbenchContributionsRegistry` 已落地，阶段为 `Starting / Ready / Restored / Eventually`。
- `ExtensionService` 与 `IWorkbenchContribution` 已收回 minimal；`src/contrib/host` 已删除。
- `src/contrib/scripting` 是现行 Workbench Contribution；`src/contrib/examples/hello` 是内置 Extension 示例库。
- `plotscope-minimal` 零 `ps_contrib_*`；`plotscope` 复用同一入口并链 `ps_contrib_scripting`。
- `src/contrib` 其余包与 `src/toolbox` 是 legacy，接回时按各自 `AGENTS.md` 改造，不恢复旧装配层。
