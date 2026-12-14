# czyt1988/data-workbench：Ribbon 与 ADS 用法学习笔记

> 参照仓库：`https://github.com/czyt1988/data-workbench`（SARibbon 作者本人的旗舰项目，commit `d82bc14`）
> 学习目的：吃透作者对 SARibbon + Qt-Advanced-Docking-System（ADS）的官方范式，校准我们的用法。

---

## 一、总体架构：应用分两大区

作者原话（`DAAppDockingArea.h`）：

> 负责 docking 窗口区域的管理，APP 分两大区域 — **RibbonArea** 和 **DockArea**，DockArea 包含所有的窗口。

| 层        | 类                                           | 职责                                           |
| --------- | -------------------------------------------- | ---------------------------------------------- |
| 主窗口    | `AppMainWindow : SARibbonMainWindow`         | 管理 DockArea / UI / Controller；UI 状态持久化 |
| Ribbon 区 | `DAAppRibbonArea`（协调者 + 6 个分文件实现） | category/panel 装配、菜单、上下文标签显隐      |
| Dock 区   | `DAAppDockingArea : DADockingAreaInterface`  | 所有中央/左/右/底部面板、焦点策略、布局序列化  |

关键设计：**RibbonArea 与 DockArea 解耦**，通过 `DAAppUI` 协调；Controller 把 mainWindow/core/actions/cmd/data/dock/ribbon 全部注入后 `initialize()`。

---

## 二、Ribbon 用法（作者范式）

### 1. 风格：默认 CompactTwoRow，且允许用户切换

```cpp
// AppMainWindow.cpp 构造
setWindowIcon(icon);                                   // ← 图标直接设到窗口，SARibbon 自动显示到标题栏左侧
ribbonBar()->setContentsMargins(3, 0, 3, 0);
ribbonBar()->setRibbonStyle(SARibbonBar::RibbonStyleCompactTwoRow);  // 默认紧凑两行
```

设置页提供 4 种风格单选（标准/紧凑 × 两行/三行），经 `DAAppConfigApplier` 应用：

```cpp
bar->setRibbonStyle(static_cast<SARibbonBar::RibbonStyles>(s.ribbonStyle));
```

**要点**：作者从不试图在 Loose 风格下做 `tabOnTitle`——文档明确「标题栏设置仅在宽松模式可见；紧凑模式下标题栏和 Tab 栏合并」。`setRibbonStyle(Compact)` 内部自动 `setTabOnTitle(true)`。这正是我们上一轮该走、最终也走通的路。

### 2. 图标：setWindowIcon 一处设置，SARibbon 自动接管

```cpp
QIcon icon(QStringLiteral(":/app/bright/Icon/icon.svg"));
setWindowIcon(icon);   // SARibbonBar 连接父窗口 windowIconChanged → titleIconWidget()->setIcon()
```

**对照我们这次的做法**：我们在 `titlebarPart` 里既 `setTitleIconVisible(true)`+`setIcon()` 又 `win->setWindowIcon()`，效果等价，但作者只在主窗口构造时 `setWindowIcon` 一处即可（SARibbon 内部 `onWindowIconChanged` 自动同步到 `titleIconWidget`）。我们的写法更显式、也覆盖了 `titleIconWidget` 默认可能不可见的情况，没问题。

### 3. Ribbon 分区：协调者 + 按上下文拆分的多文件

`DAAppRibbonArea` 把巨大 ribbon 拆成：

- 协调者 `DAAppRibbonArea.cpp`：装配顺序（`buildRibbon`）、菜单、主/数据/视图/绘图标签、上下文显隐、文本重置
- 按上下文分文件：`DAAppRibbonAreaTable / Workflow / Chart / Stats / Agent .cpp`

`buildRibbon()` 顺序：

```text
buildRibbonMainCategory → Data → View → Figure → Agent
→ buildRibbonQuickAccessBar
→ buildContextCategoryTable / Workflow / Chart / Stats
```

`build*` 函数**不读隐式状态**（`mContextXxx`、`mDockArea`），父容器全部参数注入——纯函数式，避免状态耦合。这是作者刻意的设计（见头文件注释）。

**上下文类别（ContextCategory）**：表格/工作流/绘图各自一个 `SARibbonContextCategory`，`showContextCategory/hideContextCategory` 按当前焦点互斥切换——这是 ADS 焦点与 Ribbon 联动的桥梁。

### 4. QuickAccessBar / 右侧按钮

`buildRibbonQuickAccessBar()`、`buildRightButtonBar(SARibbonBar*)`——快速访问栏和右侧系统按钮区各自独立构建。

---

## 三、ADS 用法（作者范式）

### 1. 全局配置集中在构造（DADockingAreaInterface::buildDock）

```cpp
ads::CDockManager::setConfigFlag(ads::CDockManager::OpaqueSplitterResize, true);
ads::CDockManager::setConfigFlag(ads::CDockManager::XmlCompressionEnabled, false);
ads::CDockManager::setConfigFlag(ads::CDockManager::FocusHighlighting, true);
mDockManager = new ads::CDockManager(q_ptr->ui()->mainWindow());
```

AppMainWindow 也补了 auto-hide 配置：

```cpp
ads::CDockManager::setAutoHideConfigFlags({ ads::CDockManager::DefaultAutoHideConfig });
```

### 2. 中央区：`setCentralWidget` 建中心 dock，其余作为中心区 tab 或四边 dock

```cpp
// 中央操作区（真正的 central）
ads::CDockWidget* createCenterDockWidget(QWidget* w, const QString& name) {
    auto* dock = new ads::CDockWidget(mDockManager, name);
    dock->setWidget(w);
    mCenterArea = mDockManager->setCentralWidget(dock);  // ← 唯一的 setCentralWidget
    return dock;
}
// 中心区 tab（图表/数据操作页与中心区同组）
createDockWidgetTabAtCenterDockArea(w, name) → createDockWidgetAsTab(w, name, mCenterArea)
```

四边 dock：`createDockWidget(w, ads::LeftDockWidgetArea/RightDockWidgetArea, name)`，其中左区三个 tab（工作流节点/图表管理/数据管理）、右区三个 tab（设置/Agent/联动表）。日志和撤销历史用 `addAutoHideDockWidget(SideBarRight, dock)` 收进右侧边栏，带未读徽章（`DABadgeDockComponentsFactory` 全局工厂，必须先于任何 dock 创建）。

管理类面板统一 `setFeature(DockWidgetClosable, false)`（不可关闭）。

### 3. 布局持久化：三段独立序列化

```cpp
QByteArray AppMainWindow::saveUIState() const {
    snapshot.geometry        = saveGeometry();       // QMainWindow 几何
    snapshot.mainWindowState = saveState();          // QMainWindow 状态
    snapshot.dockingState    = mDockArea->dockManager()->saveState();  // ADS 状态（独立）
    return serializeAppWindowState(snapshot);
}
```

恢复时三段分别 `restoreGeometry / restoreState / dockManager()->restoreState`。启动时抓默认快照 `mDefaultUIStateSnapshot` 供「恢复默认布局」用。

**重要陷阱**：`CDockManager::saveState()` **不递归嵌套管理器**——嵌套的 figure 布局必须由 `DAChartOperateWidget::saveChartLayout()` 单独保存。

### 4. 嵌套停靠 + FocusHighlighting 陷阱（最有价值的一条）

`DAChartOperateWidget` 内部再持一个**嵌套 `CDockManager`**，每个 figure 是纯 `QWidget`（不继承 `ads::CDockWidget`），由 `ads::CDockWidget` 包装加入嵌套管理器；构造时 `lockDockWidgetFeaturesGlobally(DockWidgetFloatable)` 全局禁止浮动、保留 Movable 做分屏。

**陷阱**：`FocusHighlighting` 开启后，`CDockFocusController` 把聚焦 dock 存为**窗口级属性**，不校验归属——顶层 dock 聚焦时，嵌套管理器的 `focusedDockWidget()` 也会返回那个顶层 dock，导致新 figure 逃逸到顶层中心区。

**规避**：新 dock 的目标 area 不从 `focusedDockWidget()` 取，而从自身维护的 figure 列表取；连 `focusedDockWidgetChanged` 时必须过滤 `dockManager()==this`。

---

## 四、与我们 plotscope 的对照

| 维度            | data-workbench（作者）                                                     | 我们 plotscope                                                         | 评价                                                                          |
| --------------- | -------------------------------------------------------------------------- | ---------------------------------------------------------------------- | ----------------------------------------------------------------------------- |
| Ribbon 默认风格 | CompactTwoRow + 可切换                                                     | CompactSingleRow（本次改）                                             | 方向一致；我们单行更省空间，作者两行信息更全                                  |
| Ribbon 图标     | 主窗口 `setWindowIcon` 一处                                                | 显式 `titleIconWidget` + `setWindowIcon`                               | 等价，我们更保险                                                              |
| Ribbon 组织     | 协调者 + 按上下文多文件、纯函数式注入                                      | 单一 `titlebarPart.cpp` + UI schema 驱动                               | 作者更适合超大型 ribbon；我们当前规模 OK                                      |
| ADS 全局配置    | 集中 `buildDock`，含 OpaqueSplitterResize/XmlCompression/FocusHighlighting | `layout.cpp` 集中配置（含 FocusHighlighting、OpaqueSplitterResize 等） | 一致                                                                          |
| 中央区          | `setCentralWidget` 建中心区 + 中心 tab                                     | `addDockWidget(CenterDockWidgetArea)`（不设 central）                  | 我们有意为之——「画布区是可停靠区域」语义，且避开 ADS 把中央排除在 dock 体系外 |
| 布局持久化      | 几何/QMainWindow 状态/ADS 状态 三段                                        | `saveState()` 含几何 + ADS                                             | 我们够用；若未来加嵌套 dock 需补独立序列化                                    |
| AutoHide 侧栏   | `DefaultAutoHideConfig` + 徽章工厂                                         | `AutoHideFlags()`（空，关闭 auto-hide）                                | 视需求；我们暂不用的话保持简单                                                |
| 焦点/上下文联动 | ContextCategory 随 ADS 焦点切换                                            | 未做 Ribbon 上下文类别                                                 | 若未来要上下文 tab，参照作者的互斥显隐                                        |

---

## 五、可直接借鉴的结论

1. **风格选择**：`setRibbonStyle(Compact)` 是 tab 与标题栏合并的唯一官方路径——我们已采用，勿再在 Loose 上做 `tabOnTitle`。
2. **图标**：`setWindowIcon` 单点设置即可驱动 SARibbon 标题栏图标（我们做了，且额外显式化，无妨）。
3. **中央区语义**：作者用 `setCentralWidget`，我们用 `addDockWidget(Center)`——两种都合法，我们的选择契合「画布可停靠」语义，不需改。
4. **若引入嵌套停靠**（如多图表分屏）：务必记住 ① 内容控件用纯 QWidget 包装，② `lockDockWidgetFeaturesGlobally(Floatable)`，③ `FocusHighlighting` 下 `focusedDockWidget()` 跨管理器不可信、要按自身列表取 area，④ 嵌套状态单独序列化。
5. **布局持久化**：若加嵌套 dock，`saveState()` 不会递归，需单独存。
6. **大型 ribbon 组织**：category/panel 构建做成不读隐式状态的纯函数，父容器参数注入——我们若继续膨胀 ribbon 可借鉴。

---

## 附：权威文件路径

- 主窗口：`src/APP/AppMainWindow.cpp`（构造 60-128；saveUIState/restoreUIState 404-457）
- Ribbon：`src/APP/Ribbon/DAAppRibbonArea.cpp`（buildRibbon 263+）
- Dock 接口：`src/DAInterface/DADockingAreaInterface.cpp`（buildDock 42-48；createCenterDockWidget 355-361）
- Dock 实现：`src/APP/DAAppDockingArea.cpp`（buildDockingArea 201-306）
- 嵌套停靠陷阱：`docs/zh/dev-guide/graphics/chart-dock-nesting.md`
- 官方文档：`/tmp/SARibbon/docs/zh/use-guide/{titlebar-setting,layout-of-SARibbon}.md`
