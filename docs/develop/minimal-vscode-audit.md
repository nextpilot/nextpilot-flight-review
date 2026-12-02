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
| `IContributionsInstaller`                                                                            | 不存在这种公共契约                      | minimal 不设此接口；贡献由 `ExtensionDescription` 自带，不另立安装器                                         |
| `VsCodeTypes.h`                                                                                      | 名字不对，内容只有 `Result` 别名        | 删除；`ICommands.h` 直接 `using foundation::Result`                                                          |
| `gui` namespace（30 个头）                                                                           | VSCode 是 `workbench`                   | 全部改 `nextpilot::plotscope::workbench`；`gui::` 引用清零                                                   |
| `registry` namespace（actions/views/contributions 混装）                                             | VSCode 无这个业务 registry 命名         | 合并进 `nextpilot::plotscope::workbench`；`registry::` 引用清零                                              |
| `parts/RibbonPart`                                                                                   | VSCode 是 `parts/titlebar/TitlebarPart` | 文件移到 `parts/titlebar/`，类改 `TitlebarPart`，Part id `workbench.titlebar`；SARibbon 只作内部 renderer    |
| `IDisposable` 的 `registry` namespace                                                                | VSCode `base/common/lifecycle`          | 改 `base::IDisposable`                                                                                       |
| `base/common/include/Events.h` 业务事件                                                              | 不属于 base                             | 移到 `contrib/dataset/Events.h`                                                                              |
| `Contribution.h` 里的 Pack 业务结构体                                                                | VSCode 无 Pack                          | 不进 minimal 公共贡献模型；只保留 `ExtensionDescription` / `ContributionParser` 需要的声明                   |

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
  -DPS_WORKBENCH_ONLY=ON -DPS_BUILD_TESTS=ON -DCMAKE_BUILD_TYPE=Debug
RUSTUP_TOOLCHAIN=stable CARGO_NET_OFFLINE=true cmake --build build-minimal -j8
QT_QPA_PLATFORM=offscreen ./build-minimal/src/minimal/code/plotscope-minimal --smoke
python3 tools/ci/check-architecture-contract.py
```

结果以当前 main 的构建与测试为准：`plotscope-minimal --smoke` 输出
`warnings=0 criticals=0 rc=0`，边界守卫与工作台守卫通过。

## 五、当前边界

- `src/product` 已删除，不存在第二产品根或 `PS_WORKBENCH_ONLY=OFF` 全量路径。
- 当前构建产品只有 `plotscope-minimal` 与 `plotscope-minimal-cli`。
- `src/contrib` 其余业务模块与 `src/toolbox` 保留源码，但默认不编译；接回时按 minimal 契约改造。

## 六、A0-M6a 收敛记录（2026-11-30）

- `ps_commands` 已改为只依赖 `ps_foundation`/Qt，不再 PUBLIC 链接 `ps_workbench`；
  `CommandService` 实现 `commands::ICommandService`，平台层不反向 include workbench。
- `CommandMetadata` 已从 `MenuRegistry` 迁回 `commands`：与 handler 同 id 空间，
  存放在 `CommandsRegistry`，经 `ICommandService` 暴露给命令面板/快捷键编辑器。
- `MenuRegistry` 不再 include `workbench/common/contributions/Contribution.h`；
  `IMenuItem` 保留 VSCode 字段 `command/group/when/value`，并保留仓内扩展键
  `order/owner/actionId/checkable/large/galleryGroup`（`order` 供 Ribbon 排序，`owner` 管卸载归属，
  其余对应 SARibbon 呈现，不是命令元数据）；
  `UiAction → IMenuItem` 的适配由装配/工作台在写菜单时完成。
- 工作台侧 `ICommands` 成为 `commands::ICommandService` 的别名，不再另立命令接口。

## 七、A0-M6c 收敛记录（2026-11-30）

- 快捷键分流不再看控件类名：`editor.multiTab` 由 `RawContextKey` 声明，工作台遍历中央区全部页签内容，按焦点所在页签的内层页签数写入；`Ctrl+Tab` 用 `when: !editor.multiTab`，`Ctrl+W` 用 `when: editor.closable`。事件过滤按键位注册表的 `sequenceFor()` 取当前键位，只按 `when` 求值；`Ctrl+W` 在编辑器焦点内不可关闭时仍给状态栏反馈。
- 启动置前不再按业务标题找面板：产品 `defaultPanels` 用 `raiseAfter` 声明默认落点（完整产品是 `data.datasetTree`），经 `Layout::focusByViewId` 置前；顺序不再由 `addDock` 先后决定。
- shell UI 命令的元数据声明迁到 `actions/WorkbenchActions.cpp`（`provider=app.shell`），`Workbench` 删除 `kShellUiCommands` 与 op 清单，只按已声明命令 id 挂 `runShellAction` 路由。

## 八、A0-M6b 收敛记录（2026-11-30）

- `ActivitySpec` 只保留 `id/label/icon/order/provider`；`panelTypes/centralEditor/centralRef/ribbonPage`
  移到 `ContributedViewContainer`，`ActivitybarPart::activityBinding()` 只从容器声明读绑定。
- `IViewsService.h` 不再 include `ViewRegistry.h` / `ICommands.h`；视图声明经
  `ContributionParser.h` 的纯数据类型传入，实现仍在装配层。
- `ps_product` 不再链接 `ps_contributions` / `ps_views`，只依赖 `Qt6::Core` 与 `ps_foundation`；
  `ProductConfiguration.h` 不反向 include `workbench/**`。
- `PanelReferenceValidator` 的 `PanelReference::source` 保留容器级来源（activity id + 字段），
  未命中诊断按来源逐条输出。

## 九、A0-M6d 收敛记录（2026-11-30）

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

## 十、A0-M6e 收敛记录（2026-11-30）

- 新增 `ServiceIdentifier<T>`、`IInstantiationService`、`IDescriptor` / `SyncDescriptor<T>`、
  `ServiceCollection`、`ServicesAccessor`；`InstantiationService` 实现
  `accessor()` / `createInstanceRaw()` / `createChild()`，取服务只走 typed accessor。
- `SyncDescriptor::supportsDelayedInstantiation()` 已接入 `createChild`：延迟项只存 descriptor，
  首次 `accessor().get()` 才 `createRaw()`；非延迟项仍在 child 构造期 eager。
- 所有权：`IDescriptor::destroyRaw` + `Entry::ownsInstance`；child 析构、`clear()`、
  `unregister()`、`unregisterOwner()` 统一走 `releaseOwned()`，descriptor 自有实例不再泄漏。
- 当前构建面：`Workbench`、`WorkbenchViewContributions`、`BuiltinWorkbenchViews`、
  `WorkbenchServices`、`ExtensionService` 只走 `accessor().get(...)`；公共头不再暴露
  `getService` / `getServiceUnchecked`。
- 单测：`tests/test_instantiation.cpp` 覆盖 accessor、`invokeFunction`、父子覆盖/回退、
  eager/delayed descriptor 的创建时机与析构归零；`ps_test_instantiation` 全绿。
- `src/contrib` / `src/toolbox` 的旧 locator 留在未编译、依赖已删头文件的旧业务树里，不恢复旧装配层；
  接回对应扩展时按当前 typed accessor 改造。

## 十一、A0-M6 P0 收口对照

| P0 项                           | 覆盖 issue | 当前证据                                                                                                                   | 状态               |
| ------------------------------- | ---------- | -------------------------------------------------------------------------------------------------------------------------- | ------------------ |
| P0-1 平台反向依赖 workbench     | M6a        | `ps_commands` 不链 `ps_workbench`；`platform/**` 已无 workbench include                                                    | 完成               |
| P0-2 菜单兼任命令元数据         | M6a        | `CommandMetadata` 归 `CommandsRegistry`，`MenuRegistry` 只存菜单项                                                         | 完成               |
| P0-3 命令 handler/元数据双表    | M6a        | `CommandsRegistry` 唯一 handler 表，`ICommandService` 统一读面                                                             | 完成               |
| P0-4 字符串服务 locator         | M6e        | 当前构建面只走 typed accessor，公共头无 `getService` / `getServiceUnchecked`；旧业务树不构建，接回时按 typed accessor 改造 | 完成（当前构建面） |
| P0-5 `IViewsService` 自包含     | M6b        | 不 include `ViewRegistry.h` / `ICommands.h`                                                                                | 完成               |
| P0-6 `ActivitySpec` 描述字段    | M6b        | 只剩 `id/label/icon/order/provider`                                                                                        | 完成               |
| P0-7 快捷键按控件类名分流       | M6c        | 改 `editor.multiTab` / `editor.closable` context key                                                                       | 完成               |
| P0-8 启动按业务标题找面板       | M6c        | 改 `ProductPanelPlacement::raiseAfter` + `Layout::focusByViewId`                                                           | 完成               |
| P0-9 shell 命令清单在 Workbench | M6c        | 声明迁 `WorkbenchActions.cpp`；`Workbench` 只留 `runShellAction` 路由                                                      | 完成               |
| P0-10 面板引用诊断丢来源        | M6b        | `PanelReference::source` 保留容器级来源                                                                                    | 完成               |
| P0-11 主题/状态栏静态与徽标混层 | M6d        | 主题/token 状态归实例，静态入口只转发；QSS 归部件，徽标归 `ActivitybarPart`                                                | 完成               |

结论：P0 11 项在当前构建产品面全部完成。旧 `src/contrib` / `src/toolbox` 不参与构建，不以其残留 locator 阻塞 M6。

## 十二、A0-M6 P1 去向

M6 的 P1 主题不再单独拆卡。需要继续的跨项目复用与组合根模板由 `A0-M7m` / `A0-M7o` 跟踪；其余项按当前 main 已失效或由 M7 的功能收口覆盖。

## 十三、A0-M7a 收敛记录（2026-12-01）

- 壳贡献归位：`shellContributes()` 作为内置 `core.workbench.shell` 的 contributes，Ribbon 3 页/7 组、diagnostics Activity 不再散落在装配层。
- 视图声明归位：`BuiltinWorkbenchViews` 进入 `src/minimal/workbench/browser/parts/views`，sidebar/panel 容器与 output/diagnostics 视图由组合根启动时声明。
- Settings 归位：`SettingsEditorWidget`、`SettingsEditorProvider`、`SettingsContribution` 收到 `src/minimal/workbench/contrib/settings/browser`；`workbench.action.openSettings` 与 `preferences.open` 在 minimal 内闭环。
- 配置实现：`MinimalConfigurationService` 只服务 minimal 的 `core.settings` 通用组，持久化直接走壳的 `ConfigurationService`。
- 落盘：`plotscope-minimal` 使用 `QStandardPaths::AppConfigLocation/settings.json`，关窗写窗口/布局/UI 配置，重启恢复；`tests/test_minimal_workbench.cpp` 覆盖。
- 清理：`ps_bare` / `PS_BUILD_BARE` 死条件、旧 `ps_test_gui_workbench` 目标从工作台构建移除；`--contributions` 输出 owner 并拦业务 owner。
