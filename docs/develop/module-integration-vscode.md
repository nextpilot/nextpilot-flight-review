# 模块接入：按 VSCode 扩展机制

## 一句话

`src/minimal` 只留 VSCode 的 `base / platform / workbench` 三层裸壳。所有业务模块一律按
VSCode 的 **内置扩展（built-in extension）** 接入：声明清单 → activation event → 只通过
服务注册贡献 → 可撤销。模块之间、模块与壳之间不许互相 `#include` 私有头，也不许直接链接
另一个模块的库。

## 三层边界

| 层        | 路径                    | 允许认识                                                                       |
| --------- | ----------------------- | ------------------------------------------------------------------------------ |
| base      | `src/minimal/base`      | 纯 Qt/STL，不认识 platform/workbench                                           |
| platform  | `src/minimal/platform`  | 服务与注册机制（commands/configuration/actions/extensions/product/theme/log…） |
| workbench | `src/minimal/workbench` | 壳：Workbench、parts、services、内置 contrib                                   |
| 模块      | `src/contrib/<module>`  | 只通过 `ps_minimal` 的公开服务面接入                                           |

`src/contrib` 不是壳的一部分，可以整目录不拷走；裸壳仍能独立编译、启动、冒烟。

## 模块 = 内置扩展

每个模块提供一份 `registry::ExtensionDescription`（VSCode `IExtensionDescription` 对位）：

```cpp
ExtensionDescription desc;
desc.identifier = "plotscope.data";  // 全局唯一，点号命名空间
desc.name = "Data";
desc.activationEvents = {"onStartupFinished", "onView:workbench.view.data"};
desc.contributes = ...;              // 与 package.json contributes 同构的纯数据
```

`contributes` 只放数据，不放代码：`commands`、`menus`、`views`、`viewsContainers`、
`customEditors`、`configuration`。壳解析后落 `MenuRegistry / ViewRegistry /
ConfigurationService`，模块自己不往全局表单里塞条目。

## 激活

组合根在 minimal 内部：`WorkbenchStarter` 建根服务容器并登记扩展，然后进入 `Workbench`。

```cpp
WorkbenchStarter starter(spec, QString());
if (!starter.registerExtension(desc, HelloExtension::create))
    return 1;
starter.startup();  // build 内 activateByEvent("onStartupFinished")
```

扩展入口只允许做注册，不做业务初始化：

```cpp
void HelloExtension::initialize(InstantiationService &services)
{
    m_commands = services.accessor().get(workbench::kCommandServiceId);
    m_commands->registerCommand("hello.say", handler);
}
```

命令必须可撤销：`dispose()` 里调用 `unregisterCommand(id)`。`deactivateExtension(id)`
会调用贡献的 `dispose()`，避免悬空命令。视图/菜单的 `owner` 整批撤仍走
`ViewRegistry::unregisterOwner` / `MenuRegistry`。

## 禁止项

- 模块 A `#include` 模块 B 的头；跨模块只走命令/服务。
- 模块直接 `new QAction`、直接改 `QMenuBar`、直接写 `QSettings`；这些归壳。
- 模块在 `minimal` 里留任何类（`AppContext`、`xxxHub`、`RegistryTree`、`Selection` 都不行）。
- 模块链接另一个模块的 target；只链 `ps_minimal`（`PRIVATE`）。
- 壳 include `contrib/`；`tools/ci/check-minimal-boundary.py` 硬拦。

## 当前落地状态

- `AppContext` 已删除；`MainWindow` 已并入唯一 `Workbench`。
- `platform/intent`、`uischema`、业务对象树 `RegistryTree` 已迁出壳。
- `ProductConfiguration` 归 `platform/product`（VSCode `platform/product` 对位）。
- `workbench/browser/shell` 已删除；服务按 `workbench/services/*` 归位。
- 组合根由 `WorkbenchStarter` 持有：根服务容器、命令层、菜单表、贡献注册表、扩展运行时；
  `Workbench` 只做布局与部件，不再自建服务。
- `WorkbenchStarter::startup()` 是唯一启动入口；产品入口只保留产品身份与扩展清单。
- `Workbench` 只接收组合根建好的服务容器，不再自建容器，也不接收父容器注入。
- `WorkbenchContributionsRegistry` 已落地，阶段为 `Starting / Ready / Restored / Eventually`。
- `ExtensionService` 与 `IWorkbenchContribution` 已收回 minimal；`src/contrib/host` 已删除。
- `src/contrib/examples/hello` 是第一个扩展示例库（`ExtensionDescription + IWorkbenchContribution`），
  不单独产出产品二进制；登记与激活链由 `tests/test_workbench_extensions.cpp` 覆盖。
  `plotscope-minimal` 保持零扩展，GUI 入口只有 `src/minimal/code/electron-browser/workbench/gui_main.cpp`。
- minimal headless CLI 入口在 `src/minimal/code/node/cli_main.cpp`；参数声明在
  `node/CliArgs.cpp`，进程内命令执行在 `node/CliProcessMain.cpp`，入口不维护命令 switch，也不加载业务命令。
- 下一步：把 `src/contrib` 的模块入口统一改成 `ExtensionDescription + IWorkbenchContribution`
  形态，再按需引入 `IExtensionContext`。
