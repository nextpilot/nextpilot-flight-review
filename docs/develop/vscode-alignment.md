# VSCode 命名对位表

用途：设计文档、提交说明、代码注释里出现的**每个新名字**，都要能在这张表里指到出处；表里没有的，先补表再用。

口径：照 VSCode 原类名、原路径，不翻译、不加复数、不换同义词。

已删除的非 VSCode 概念：`ShellBinder`（“绑定器”这一层）。现状是 ADS 停靠体系生命周期归 `Layout`（对位 `WorkbenchLayout` + `Grid`），各区域装配归各自的 `Part`（`RibbonPart` / `ActivitybarPart` / `SidebarPart` / `PanelPart` / `EditorPart` / `StatusbarPart`），`MainWindow` 只做 Workbench 组装。表里 `⚠️` 的行表示路径/命名尚未核对，引用前必须用源码或官方文档核一次，核完改成 `✅` 或删掉。

## 1. 结构类（workbench 布局与控件）

| 本项目                    | VSCode 对位                                    | 出处（VSCode 仓 `src/` 下）                                                       | 状态                                                             |
| ------------------------- | ---------------------------------------------- | --------------------------------------------------------------------------------- | ---------------------------------------------------------------- |
| `Part`                    | `Part`                                         | `vs/workbench/browser/part.ts`                                                    | ✅                                                               |
| `WorkbenchLayout`         | `Layout`（类名无前缀；本项目加前缀属仓内习惯） | `vs/workbench/browser/layout.ts`                                                  | ✅（前缀差异已知）                                               |
| `EditorPart`              | `EditorPart`                                   | `vs/workbench/browser/parts/editor/editorPart.ts`                                 | ✅                                                               |
| `SidebarPart`             | `SidebarPart`                                  | `vs/workbench/browser/parts/sidebar/sidebarPart.ts`                               | ✅                                                               |
| `ActivitybarPart`         | `ActivitybarPart`                              | `vs/workbench/browser/parts/activitybar/activitybarPart.ts`                       | ✅                                                               |
| `StatusbarPart`           | `StatusbarPart`                                | `vs/workbench/browser/parts/statusbar/statusbarPart.ts`                           | ✅                                                               |
| `RibbonPart`              | `TitlebarPart`                                 | `vs/workbench/browser/parts/titlebar/titlebarPart.ts`                             | ⚠️（本仓顶部 chrome 由 SARibbon 承载，卡面沿用 `RibbonPart` 名） |
| `PanelPart`               | `PanelPart`                                    | `vs/workbench/browser/parts/panel/panelPart.ts`                                   | ✅                                                               |
| `Grid`                    | ADS `CDockManager`（由 `Layout` 持有）         | `vs/workbench/browser/grid.ts`                                                    | ✅（借第三方网格实现，语义对位 `Grid`）                          |
| `CompositeBar`            | `CompositeBar`                                 | `vs/base/browser/ui/compositebar/compositeBar.ts`                                 | ✅                                                               |
| `ViewPane`                | `ViewPane`                                     | `vs/workbench/browser/parts/views/viewPane.ts`                                    | ✅                                                               |
| `PaneView`                | `PaneView`                                     | `vs/base/browser/ui/splitview/paneview.ts`（新版可能移到 `paneview/paneview.ts`） | ⚠️                                                               |
| `ViewContainerModel`      | `ViewContainerModel`                           | `vs/workbench/browser/parts/views/viewContainerModel.ts` 或 `services/views/…`    | ✅                                                               |
| `ActivityAction`          | `ActivityAction`                               | `vs/workbench/browser/parts/activitybar/activityAction.ts`                        | ⚠️                                                               |
| `NumberBadge`             | `NumberBadge`                                  | `vs/base/browser/ui/badge/badge.ts`                                               | ⚠️                                                               |
| `ActionBar`               | `ActionBar`                                    | `vs/base/browser/ui/actionbar/actionbar.ts`                                       | ✅                                                               |
| `MenuId` / `MenuRegistry` | 同名                                           | `vs/platform/actions/common/actions.ts`                                           | ✅                                                               |
| `IAction`                 | `IAction`                                      | `vs/base/browser/ui/actionbar/actionbar.ts`                                       | ✅                                                               |
| `IMenuItem`               | `IMenuItem`                                    | `vs/platform/actions/common/actions.ts`（`appendMenuItem`/`getMenuItems` 的条目） | ✅                                                               |
| `LineNumbers`             | `LineNumbers`（view part）                     | `vs/editor/browser/viewParts/lineNumbers/lineNumbers.ts`                          | ✅                                                               |
| `FindWidget`              | `FindWidget`                                   | `vs/editor/contrib/find/browser/findWidget.ts`                                    | ✅                                                               |
| `FindController`          | `FindController`                               | `vs/editor/contrib/find/browser/findController.ts`                                | ✅                                                               |
| `TokenTheme`              | `TokenTheme`                                   | `vs/editor/common/languages/supports/tokenization.ts`                             | ✅                                                               |
| `revealLineInCenter()`    | `ICodeEditor.revealLineInCenter`               | `vs/editor/common/editorCommon.ts`                                                | ✅                                                               |
| `AbstractTextEditor`      | `AbstractTextEditor`                           | `vs/workbench/browser/parts/editor/textEditor.ts`                                 | ✅（Qt 侧合并 EditorPane 与 CodeEditorWidget 两层）              |
| `TextFileEditor`          | `TextFileEditor`                               | `vs/workbench/contrib/files/browser/editors/textFileEditor.ts`                    | ✅（继承 `AbstractTextEditor`）                                  |

## 2. 服务与契约

| 本项目                                                                                  | VSCode 对位                                                                                                         | 出处                                                                                                                                | 状态                                             |
| --------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------ |
| `IEditorService`                                                                        | `IEditorService`                                                                                                    | `vs/workbench/services/editor/common/editorService.ts`                                                                              | ✅                                               |
| `IEditorResolverService`                                                                | 同名                                                                                                                | `vs/workbench/services/editor/common/editorResolverService.ts`                                                                      | ⚠️                                               |
| `IStatusbarService`                                                                     | 同名                                                                                                                | `vs/workbench/services/statusbar/browser/statusbarService.ts`                                                                       | ✅（工作台内实现面在 `StatusbarPart`）           |
| `IViewDescriptorService`                                                                | 同名                                                                                                                | `vs/workbench/services/views/common/viewDescriptorService.ts`                                                                       | ⚠️                                               |
| `StatusBarItem` / `createStatusBarItem`                                                 | `vscode.StatusBarItem` / `vscode.window.createStatusBarItem`                                                        | 《API 参考》StatusBarItem                                                                                                           | ✅                                               |
| `contributes.customEditors`                                                             | 同名                                                                                                                | 《扩展清单》`contributes.customEditors`（`viewType`/`displayName`/`selector` 均必填）                                               | ✅                                               |
| `CustomEditorProvider` / `registerCustomEditorProvider`                                 | 同名                                                                                                                | 《API 参考》CustomEditorProvider                                                                                                    | ✅                                               |
| `contributes.configuration` / `ConfigurationSpec` / `ConfigurationProperty`             | `contributes.configuration`（扁平 `properties` 点号键）                                                             | 《扩展清单》`contributes.configuration`                                                                                             | ✅                                               |
| `IConfigurationService`                                                                 | `IConfigurationService`                                                                                             | `vs/platform/configuration/common/configuration.ts`                                                                                 | ✅                                               |
| `SettingsEditorWidget`（viewType `workbench.editor.settings2`）                         | `SettingsEditor2`（editor pane ID = `'workbench.editor.settings2'`；input typeId 是 `'workbench.input.settings2'`） | `vs/workbench/contrib/preferences/browser/settingsEditor2.ts`；`vs/workbench/services/preferences/common/preferencesEditorInput.ts` | ✅                                               |
| `workbench.action.openSettings`                                                         | 同名（内置命令）                                                                                                    | 《API 参考》commands / `vs/workbench/contrib/preferences/browser/preferencesContribution.ts`                                        | ✅                                               |
| `IWorkspace`（服务 id `vscode.workspace`）                                              | `vscode.workspace`（`Workspace` 命名空间）                                                                          | `vs/workbench/api/common/extHostWorkspace.ts`；`src/vs/workbench/services/workspaces/common/workspaceService.ts`                    | ✅                                               |
| `IDisposable` / `Disposable` / `toDisposable`                                           | 同名                                                                                                                | `vs/base/common/lifecycle.ts`                                                                                                       | ✅                                               |
| `ContextKeyExpr`（`libs/command/include/command/ContextKeyExpr.h`）                     | `ContextKeyExpr`（`ContextKeyExpr.deserialize` / `and` / `or` / `not` / `equals` / `evaluate`）                     | `vs/platform/contextkey/common/contextkey.ts`                                                                                       | ✅                                               |
| `ContextKeyService`（`ContextKeyService.h`；`ContextKeyScope` = Shell/Panel/View 三层） | `ContextKeyService` / `ContextKeyScope`（`createScoped`、`getValue`）                                               | `vs/platform/contextkey/common/contextkey.ts`                                                                                       | ✅（固定三层 + overlay，无 createScoped 动态树） |
| `RawContextKey`（`libs/command/include/command/RawContextKey.h`）                       | `RawContextKey<T>`（`key()` / `getValue()` / `setValue()` / `reset()`）                                             | `vs/platform/contextkey/common/contextkey.ts`                                                                                       | ✅（服务以参数传入，仓内无全局单例）             |

## 3. 无 VSCode 对位（仓内类型，注释里必须标注“无 VSCode 对位”）

| 本项目                                                                                         | 说明                                                                                                                                                                                                                                                                                                                                                                                                                |
| ---------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `ResourceRef`                                                                                  | VSCode 用 `URI` + `IEditorInput`；本仓以单个 ref 代替，属**适配层**，不是照抄                                                                                                                                                                                                                                                                                                                                       |
| `Subscription`                                                                                 | 事件退订的仓内映射（`= QMetaObject::Connection`）；VSCode 的事件订阅同样返回 `Disposable`，映射差异见 §5                                                                                                                                                                                                                                                                                                            |
| `ExtensionRegistry`                                                                            | 仓内**唯一**扩展注册表：内置扩展 contributes 与工具箱 Pack 汇入同一张表（两者数据独立、并列不互转）。VSCode 无同名单例类；机制对应内置扩展扫描/登记面 `vs/workbench/services/extensions/common/builtinExtensionsScannerService.ts`。现状保留并按“模块 = 内置扩展”演进，**不随工作台布局移除**。落点：`src/libs/registry/include/ExtensionRegistry.h`                                                                |
| `StatusHub`                                                                                    | 状态栏运行态登记处（声明 + 常驻文案 + 瞬时消息）。VSCode 对位 `IStatusbarService` / `vscode.StatusBarItem`（见 §2），本类是仓内实现面，仍在 `src/libs/context/include/StatusHub.h`，不移除                                                                                                                                                                                                                          |
| `AppContext::evaluateWhen` / `setCommandHooks`                                                 | 模块呈现层求值接缝：`ps_context` 不依赖 `ps_command`，工作台把“执行 + 求值”两个能力挂上来。VSCode 中模块直接注入 `IContextKeyService`，无此间接层；属**适配层**，按现状保留。落点：`src/libs/context/include/AppContext.h`                                                                                                                                                                                          |
| `ContributionParser`                                                                           | contributes 清单解析器：JSON → `ContributesDoc` 纯数据。VSCode 无同名类；对位扩展点清单解析一侧 `IExtensionPointManager`（`vs/platform/extensions/common/extensionsRegistry.ts`，⚠️ 路径待核）。落点：`src/libs/registry/include/ContributionParser.h`                                                                                                                                                              |
| `DialogLauncherHub`                                                                            | 模态对话框启动器表（D18a）：工作台只按动作 id 触发业务对话框，不 include、不构造对话框。VSCode 无对位，属仓内解耦接缝；现状保留，仍在 `src/libs/registry/include/DialogLauncherHub.h`，**不移除**                                                                                                                                                                                                                   |
| `ConfigurationSpec.id`                                                                         | ⚠️ 无 VSCode 对位：VSCode 的 `contributes.configuration` 只有 `title`，分组靠标题；本仓的分组稳定 id 仅供 `openSettings(section)` 精确聚焦                                                                                                                                                                                                                                                                          |
| `automotive.canBrowser`（views 声明，owner `automotive`，area auxiliary）                      | ⚠️ 无 VSCode 对位：CAN 报文浏览器是领域面板，其形态（列/分组/格式化）由 DBC 定义，VSCode 无对应视图形态；落 auxiliary 区，A2c 表 A 末行                                                                                                                                                                                                                                                                             |
| `IWorkspace::sourceDrivers`/`messageParsers`/`extensionIds`/`itemContextsFor`/`reportTemplate` | ⚠️ 无 VSCode 对位：清单归 `IExtensionPointManager`（`vs/platform/extensions/common/extensionsRegistry.ts`，⚠️ 路径待核）读、激活/查询归 `IExtensionService`（`vs/workbench/services/extensions/common/extensionService.ts`，公开面 `vscode.extensions`）。目标模型下内置扩展经 `ExtensionService` 激活后把 contributes 挂进 `ExtensionRegistry`；业务运行面仍经 `vscode.workspace` 只读查询面取贡献数据（A0 §八.3） |
| `IconRegistry`（工作台 theme 静态单例表）                                                      | ⚠️ 对位 VSCode 的图标注册（`ThemeIcon`/`contributes.icons`）但**降级实现**：VSCode 扩展经清单贡献图标文件，本仓由模块呈现层装配时生成 `QIcon` 注册（如 `PlotThumbnails::registerIcons` 写入 `plot/<kind>`）；刻意不造 `IIconService`（A2c 打回线 5），工作台只 `IconRegistry::instance().icon(id)` 查表                                                                                                             |

## 4. 值域字符串

- 菜单 place：`menubar/<pageId>`（VSCode `MenuId.MenubarFile = 'menubar/File'` 同形），**不许写成点号**。
- 其余 place 走 VSCode 原值：`view/title`、`view/item/context`、`viewContainer/title`。
- `customEditors[].viewType` 全局唯一；重复 → 后到者拒载 + 诊断，且**非法条目不得占 id**（校验通过再 `claimId`）。
- `contributes.configuration[].properties` 的键是**相对键**：不带 scope 前缀（`theme`、`startup.recovery`、`plot.time.format`）。落盘位置由声明的 `scope` 决定（App → `app/<key>`，Workspace → `ws/<key>`），消费方按同一相对键以 `scopedValue(App, key)` 读取；键里出现 `app/` 前缀会落成 `app/app/<key>`，视为 bug。

## 5. 撤销三件套（边界写死，不许互相替代）

| 场景                               | 类型                                                   | 谁负责                               |
| ---------------------------------- | ------------------------------------------------------ | ------------------------------------ |
| 运行层注册（provider、状态栏条目） | `IDisposable`（`std::unique_ptr`，`dispose()` 幂等）   | 注册者持有；owner 卸载时宿主代撤     |
| 事件退订                           | `workbench::Subscription`（`QMetaObject::Connection`） | `ISubscriptions::add` / `disposeAll` |
| owner 整批撤                       | `unregisterOwner(owner)`                               | registry 表自身                      |

禁止：三者互相替代；`IDisposable` 自带 owner 撤销（第二套聚合）；拿 `Subscription` 当注册句柄。

## 6. 参考项目与边界

原则：**借结构，不借代码，不借依赖。** 看别人的项目是为了确认某个部件的形状，不是把它的技术栈搬进来。

### 可借鉴（只取结构，采用前先核源码）

| 来源                          | 借什么                                                                                                 | 对应本仓                                                                                                                     |
| ----------------------------- | ------------------------------------------------------------------------------------------------------ | ---------------------------------------------------------------------------------------------------------------------------- |
| ADS `examples/centralwidget`  | 编辑区作为**永久中央区**，不走普通 dock 的关/浮逻辑                                                    | 中央区 `EditorPart`                                                                                                          |
| ADS Perspective 保存/恢复     | 布局二进制流 + 恢复顺序                                                                                | `Layout::saveState/restoreState` + `MainWindow::captureState/applyState`（已收进 Workbench 层）                              |
| ADS `examples/dockindock`     | **只看不取**：嵌套分组属于“面板再嵌面板”，本仓视图层级只到 `sidebar / panel / auxiliary`，不引入第四层 | —                                                                                                                            |
| 通用命令面板实现（QuickOpen） | 搜索框 + 模糊匹配 + 最近项                                                                             | `workbench.action.showCommands`（内建命令最小集）；**候选来源必须是 `commands` / `MenuRegistry` 贡献，工作台不许自带命令表** |

### 命令面板的两段结构（A0-M7j / IKZGRK）

快速访问面板 `CommandPalette` 拆成两段，对位 VSCode Quick Access 的 provider + 打分模型：

1. **前缀 provider 分派**（`QuickAccessProvider.h`）：同一面板按输入首字符分派数据源——`""` 默认（`buildQuickItems`，编辑器/面板/Activity）、`">"` 命令（`buildCommandItems`）、`":"` 行号（`buildLineItems`）、`"@"` 符号（`buildSymbolItems`）、`"%"` 文件搜索（`buildFileItems`）。后三者里的跳转类动作调 `AbstractTextEditor::revealLineInCenter`，文件项复用 file-explorer 的 `editorService` 打开链。对位 VSCode `IQuickAccessProvider` 的 prefix / placeholder / provide。Ctrl+Shift+P 预填 `>`、Ctrl+P 走默认；删掉前缀回退默认，Esc 关闭并归还焦点。
2. **模糊打分 + 排序**（`FuzzyScore.h/.cpp`）：`scoreFuzzy(query, target)` 一维扫描，连续命中/词边界/camelCase/首字符命中加分、gap 惩罚，不匹配返回 -1；标题拼接串与命令 id 各打一次取高值。排序为「分数降序 → 同分看 MRU → 保持原序」，灰显项（`reason` 非空，含 `when` 不满足/`disabledReason`）仍展示但统一置后、回车不执行。

**`@` / `%` 的数据源边界**：两者走最小可用数据源，不依赖重量级服务——`@` 纯文本正则扫活动编辑器文档的声明行（非 LSP 符号表，见[架构概览](architecture.md#快速访问面板quick-access)）；`%` 遍历 `workspaceFolder`（上限 500 项）。升级为语义级符号跳转 / ripgrep 文件索引需各自先有 `DocumentSymbolProvider` / search service 数据源，单独开卡。

### 中央区多组（EditorGroup）

中央区由若干 `EditorGroup` 组成，每组一条页签栏、一个当前页；打开内容默认落激活组。

- 分裂：以激活组 area 为参照 `CDockManager::addDockWidget(RightDockWidgetArea, placeholderDock, area)`，新组先用占位 dock 占住 area，首个内容到达时替换。
- 空组回收：中央页签显式开 `DockWidgetDeleteOnClose`——ADS 默认的“关闭”只把页签隐藏、仍留在 area 里，空组会永远判不空；组内最后一个页签销毁后 area 一并消失，组从列表移除。首组常驻，不回收。
- 跨组拖拽：中央 area 的 `allowedAreas` 只放 `CenterDockWidgetArea`，页签可在组间拖，拖向侧边栏或浮窗被拦回。
- 激活组：`CDockManager::focusedDockWidgetChanged` 与各组 `CDockAreaWidget::currentChanged` 双路同步；命中已有页签时先激活它所在的组再置前。
- 范围外：组布局的持久化恢复。

### 同文档多视图（IEditorInput）

同一资源（如一个脚本文件）可以在两个组各开一份视图，两视图共享同一份模型。

- 身份：`ResourceRef` 的同一性只认 `uri + mime`，`title` 只作页签显示名。
- 模型：`IEditorInput`（`workbench/common/editor/IEditorInput.h`）持有共享模型与脏态；一个资源一个输入，多视图共用。
- 契约：`IEditorProvider::createInput()` 默认返回 `nullptr`（不支持共享，退化为「一资源一视图」）；`createView()` 默认委托 `createEditor`，既有 provider 不改也能编译。
- 归属：输入类型由 provider 自持（`createView` 用 `dynamic_cast` 校验，类型不符返回空），服务层缓存键带 `viewType`，同一资源换 provider 不复用上一家的模型。
- 服务层：`EditorService` 按「资源键 → 共享输入」「资源键 → 视图列表」两级索引；落点组已有该资源视图则置前，已在别的组且支持共享则用同一个输入再建一份视图，不支持共享维持旧行为；所有视图关闭后丢弃输入，下次打开重新读盘。
- 内置文本编辑器：`TextFileInput` 持文本与脏态，`TextFileEditor` 只作视图；视图编辑后 provider 把内容对齐到其余视图（各视图仍持有自己的页面文档），保存走文件、保存后同资源所有视图一起清脏。
- 壳侧行为：工作台只认 `IEditorProvider::createInput` / `createView` 这两个口——同一 ref 输入建一次、每多一组建一份视图；同一组重复打开聚焦已有页签；不实现 `createInput` 的 provider 退化为「一资源一视图」。视图是否还开着按「在不在某个组里」判定（页签关掉后控件可能只是隐藏），全部关掉即丢弃输入，再打开重新建模型。壳不认识仪表、画布、曲线这些业务概念。
- 保存通知：视图 Ctrl+S 与 provider `save(ref)` 收敛到同一路径，保存只由 `savedCallback` 一个通道通知——更新共享模型、对齐落盘内容、同资源所有视图一起清脏，`dirtyCallback` 只负责报脏。
- 同步细节：模型随每次内容变化即时更新，视图间对齐按 150ms 防抖；对齐只替换不同的中段，保留其余视图的选区（anchor/position）与撤销栈（对位 VSCode「多视图共享模型、各自视图态独立」）。
- 范围外：画布（`plot.workspace` / `plot.instrument`）的多实例**接入**另立卡——壳侧口子已就绪，缺的是业务 provider 实现 `createInput`/`createView`（画布文档状态要先从面板组件抽成模型）。

### 明确否决

| 项目/方案                                            | 否决理由                                                                                                                 |
| ---------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------ |
| Perseus IDE（C++23 + Qt6 + Qt WebEngine + xterm.js） | 技术栈方向不同：我们要绘图分析工作台，不是 IDE；WebEngine 与终端会显著抬高构建/打包成本（CI 三平台），且本项目无终端需求 |
| CodeAstra / CodeWizard（tree-sitter、LSP）           | 成熟度与规范不足；LSP/tree-sitter 不属于编辑器契约层，也不属于布局层                                                     |
| QCodeEditor                                          | Qt5 时代产物，Qt6 适配与维护成本高；高亮需求用 `QSyntaxHighlighter` 自写规则即可                                         |
| CodeMirror / Monaco / 任何嵌入式编辑器内核           | 浏览器栈与本项目 Qt Widgets + SARibbon + ADS 的 UI 栈冲突，体积与 IPC 成本不可接受                                       |

### 第三方依赖白名单

`src/3rdparty/` 现只有：`ads`（Qt Advanced Docking System，vendored，基线提交见 `src/3rdparty/ads/VENDOR.md`）、`saribbon`、`lua`、`mavlink`。

- 新增任何 **UI 类**第三方库 = 先改本节白名单并取得评审同意，**不许在改动里顺手引入**；
- 数据/协议类库（如新的日志格式解析器）按模块边界单独评审，不进工作台。

### 编辑器能力边界（写死）

- 现在：`BuiltinTextEditor` = `QPlainTextEdit` + `QFile`，只保证打开/编辑/保存；`canvas` 走 `customEditors` 的自定义编辑器类型。
- 之后：语法高亮（`QSyntaxHighlighter`，规则数据放扩展包）、折叠、补全、跳转属**独立能力**，不得混进编辑器契约层——契约层一旦长进编辑器功能，工作台就会重新开始“懂业务”。

## 7. 维护规则

1. 新名字 = 表里加一行；加不出来就说明它不该被造。
2. `⚠️` 行使用前必须核一次，核完改 `✅` 或删掉——不许“大概是这个路径”就写进文档或代码。
3. 本表只覆盖本项目实际用到、需要写进设计与代码的名字，不追求覆盖全 VSCode。
