# minimal 对照 VSCode 审计（第三轮）

审计对象：`src/minimal/`。基准：VSCode `src/vs/{base,platform,workbench}` 的分层、命名与职责。
结论：**VSCode 没有的机制已删除；命名已收敛到 `base / workbench`。剩余是 Renderer 选型，不是概念债。**

## 一、先回答判断：VSCode 有没有 `IActionProvider`

**没有。** VSCode 菜单是 `MenuRegistry.appendMenuItem(menuId, IMenuItem)` + `IMenuItem.when`
（`platform/actions/common/actions.ts`），没有 per-menu provider，也没有工作台侧的
`registerActionProvider` / `actionProvidersFor`。带 `Provider` 名字的是
`CodeActionProvider` / `CustomEditorProvider`，与菜单不是一回事。

因此按 VSCode 方式处理：**删掉 `IActionProvider`，动态菜单改走 `MenuRegistry`。**

## 二、本轮已删除/收敛

| 原内容                                                                                               | VSCode 判定                             | 处理                                                                                                         |
| ---------------------------------------------------------------------------------------------------- | --------------------------------------- | ------------------------------------------------------------------------------------------------------------ |
| `IActionProvider` + `ActionProviderDecl` + `ViewRegistry::registerActionProvider/actionProvidersFor` | 不存在                                  | 全删；`AnalysisModule` 的最近/收藏改为运行期 `MenuRegistry.removeMenuItems + appendMenuItem`，owner 整批撤销 |
| `IContributionsInstaller`                                                                            | 不存在这种公共契约                      | 从 minimal 删除；assembly 的 `ContributionsInstaller` 降为内部具体类                                         |
| `VsCodeTypes.h`                                                                                      | 名字不对，内容只有 `Result` 别名        | 删除；`ICommands.h` 直接 `using foundation::Result`                                                          |
| `gui` namespace（30 个头）                                                                           | VSCode 是 `workbench`                   | 全部改 `nextpilot::plotscope::workbench`；`gui::` 引用清零                                                   |
| `registry` namespace（actions/views/contributions 混装）                                             | VSCode 无这个业务 registry 命名         | 合并进 `nextpilot::plotscope::workbench`；`registry::` 引用清零                                              |
| `parts/RibbonPart`                                                                                   | VSCode 是 `parts/titlebar/TitlebarPart` | 文件移到 `parts/titlebar/`，类改 `TitlebarPart`，Part id `workbench.titlebar`；SARibbon 只作内部 renderer    |
| `IDisposable` 的 `registry` namespace                                                                | VSCode `base/common/lifecycle`          | 改 `base::IDisposable`                                                                                       |
| `base/common/include/Events.h` 业务事件                                                              | 不属于 base                             | 移到 `contrib/dataset/Events.h`                                                                              |
| `Contribution.h` 里 7 个 Pack 业务结构体                                                             | VSCode 无 Pack                          | 移到 `contrib/host/registry/PackContribution.h`                                                              |

## 三、仍保留的仓内差异（有意识选择）

这些不是“漏搬”，而是 VSCode 没有对等物、但壳必须有的渲染/产品约束：

| 项                                                 | 原因                                                                            |
| -------------------------------------------------- | ------------------------------------------------------------------------------- |
| SARibbon 渲染（`TitlebarPart` 内部）               | 用户要求无边框 + ribbon 外壳；VSCode `TitlebarPart` 只是对位命名，不提供 ribbon |
| `RibbonPageDecl` / `RibbonGroupDecl`               | SARibbon 的页/组展示元数据；读取仍走 `MenuRegistry`，不另立命令通道             |
| `ProductConfiguration` + `PanelReferenceValidator` | 产品身份与面板引用校验是产品层职责，VSCode product 配置无同名类                 |
| `ContextKeyScope::Global/Panel/View`               | `ContextKeyService` scoped 树的仓内简化；行为已对齐，未做完整树                 |
| `ThemeTokens` 静态色表                             | 纯 token 色表；主题状态在 `ThemeManager` 实例，服务面是 `IThemeService`         |

## 四、验收

```bash
RUSTUP_TOOLCHAIN=stable CARGO_NET_OFFLINE=true cmake -S . -B build-minimal -G Ninja \
  -DPS_WORKBENCH_ONLY=ON -DPS_BUILD_TESTS=OFF -DCMAKE_BUILD_TYPE=Debug
RUSTUP_TOOLCHAIN=stable CARGO_NET_OFFLINE=true cmake --build build-minimal -j8
QT_QPA_PLATFORM=offscreen ./build-minimal/src/product/minimal/plotscope-minimal --smoke
python3 tools/ci/check-minimal-boundary.py
```

本轮结果：构建 0 error，冒烟 `warnings=0 criticals=0`，边界守卫
`contrib 不碰外壳，minimal 不认识 contrib`。

## 五、剩余动作

1. 把 `RibbonPageDecl` / `RibbonGroupDecl` 的读取彻底并到 `MenuRegistry`（当前仍由 `TitlebarPart`
   聚合 `IExtensionService::getExtensions()` 的 contributes）。
2. `src/product/assembly` 按 `src/product/core/App` 新组合根重写；`AppContext` / `SettingsStore` 不再出现。
3. 完整产品接回主构建后再跑 `PS_WORKBENCH_ONLY=OFF`。

## 六、A0-M6a 收敛记录（2026-11-30）

- `ps_commands` 已改为只依赖 `ps_foundation`/Qt，不再 PUBLIC 链接 `ps_workbench`；
  `CommandService` 实现 `commands::ICommandService`，平台层不反向 include workbench。
- `CommandMetadata` 已从 `MenuRegistry` 迁回 `commands`：与 handler 同 id 空间，
  存放在 `CommandsRegistry`，经 `ICommandService` 暴露给命令面板/快捷键编辑器。
- `MenuRegistry` 不再 include `workbench/common/contributions/Contribution.h`；
  `IMenuItem` 只保留 VSCode 字段 `command/group/when/value/order/owner`，
  `UiAction → IMenuItem` 的适配由装配/工作台在写菜单时完成。
- 工作台侧 `ICommands` 成为 `commands::ICommandService` 的别名，不再另立命令接口。

## 七、A0-M6c 收敛记录（2026-11-30）

- 快捷键分流不再看控件类名：`editor.multiTab` 由 `RawContextKey` 声明，工作台遍历中央区全部页签内容，按焦点所在页签的内层页签数写入；`Ctrl+Tab` 用 `when: !editor.multiTab`，`Ctrl+W` 用 `when: editor.closable`。事件过滤按键位注册表的 `sequenceFor()` 取当前键位，只按 `when` 求值；`Ctrl+W` 在编辑器焦点内不可关闭时仍给状态栏反馈。
- 启动置前不再按业务标题找面板：产品 `defaultPanels` 用 `raiseAfter` 声明默认落点（完整产品是 `data.datasetTree`），经 `Layout::focusByViewId` 置前；顺序不再由 `addDock` 先后决定。
- shell UI 命令的元数据声明迁到 `actions/WorkbenchActions.cpp`（`provider=app.shell`），`Workbench` 删除 `kShellUiCommands` 与 op 清单，只按已声明命令 id 挂 `runShellAction` 路由。

## 八、A0-M6d 收敛记录（2026-11-30）

- `ThemeManager` 实现 `IThemeService`：主题 id 用 string（`light`/`dark`），服务面提供
  `currentTheme/setTheme/color/onDidChangeTheme`；`ThemeManager::Theme` 只留实现内部，
  不进 common 接口。工作台创建后注册为 `vscode.theme`。
- 主题与扩展 token 状态只存实例：删 `g_activeTheme`/`g_extTokens` 进程级静态表；
  绘制委托的静态入口只转发到当前实例，保留过渡兼容。
- 扩展 token 读回拆成 `IThemeTokensService`，装配层的 `ThemeTokensServiceAdapter`
  只供 token，不再冒充完整主题服务。
- SARibbon/ADS 选择器移出 `ThemeManager`：`TitlebarPart::applyTheme` 生成 ribbon QSS，
  `Layout::applyDockTheme` 生成 dock QSS，`ThemeManager` 只发 token/palette。
- `IStatusbarService` 删除 `setActivityBadge`；徽标只走 `ActivitybarPart::setBadge`，
  状态栏服务不再保留 badge handler。
