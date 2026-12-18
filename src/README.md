# PlotScope src

PlotScope 是一个 Qt/C++ 桌面工作台。壳负责区域、页签、命令、通知、设置和编辑器宿主，业务通过贡献或扩展接入。参考模型固定在 VSCode `1.148.0`，但不引入 Node / Electron；ADS 负责停靠，SARibbon 负责顶部 ribbon。

`src/minimal` 是通用最小工作台，可独立发布、可复用于其他应用。它不认识 PlotScope 业务，也不允许 include 任何业务头文件。

## 目录

`src/` 顶层只有两棵树加 vendored：

- `minimal/`：通用工作台壳（骨架），只做工作台本身。
- `plotscope/`：产品树（业务面），内部分四层：
  - `plotscope/base/`：产品底座（`Result`、错误码表），最底层。
  - `plotscope/platform/`：数据侧基础服务契约（运行时桥 / 落盘与缓存 / 字节获取与目录监听）。**当前是空层**，只有说明，见 `src/plotscope/platform/README.md`。
  - `plotscope/dataengine/`：数据平面（uischema 参数表 / 解析器契约 / transform / 数据集模型 + Rust kernel），相当于 VSCode `vs/editor/` 的位置。
  - `plotscope/workbench/contrib/`：普通 Workbench Contribution，随产品目标编译。
  - `plotscope/toolbox/`：官方内置 Extension，随宿主编译，不动态扫描。当前是 legacy。
- `plugin/`：第三方 Extension 的规划目录，运行时扫描加载。当前尚未建立。
- `3rdparty/`：vendored 第三方库。

Rust 数据平面在 `plotscope/dataengine/common/model/kernel/`，只经 C ABI 进入。方向单向：plotscope 可以引 minimal 的公共头，minimal 不许引 plotscope 任何一件。

## 三种接入方式

**普通贡献**：跟产品一起编译，不伪装成扩展。初始化时自己声明视图、编辑器和命令，退出时自己撤销。

**官方内置扩展**：有完整的扩展描述和贡献清单，由宿主直接编译、链接和激活，不走运行时扫描。

**第三方扩展**：按目录扫描、加载动态库。数据通过 C ABI，贡献通过工作台贡献接口，界面通过 uischema，不改壳源码。

三类不混用：普通贡献不装成扩展；内置扩展不靠扫描；第三方扩展不反向依赖壳内部。

## 当前状态

工作台模式构建最小工作台与五个贡献：`scripting` / `examples/hello` / `protocol` / `plot` / `dataload`，外加内置编辑器 `ps_editor_scintilla`（Scintilla 文本编辑器，位于 `src/minimal/editor/browser/{widget,contrib}/scintilla/`，属 minimal 内置编辑器而非业务贡献）。最小产物不带业务。`plotscope`（GUI）链接 scripting/protocol/plot/dataload 四个贡献与 `ps_editor_scintilla`；`plotscope-cli`（headless）链接 scripting/protocol/plot/dataload 四个（内置编辑器属 GUI，CLI 不链）。`examples/hello` 仅编入库、未链入产品。`dataload` 提供进程级数据中枢、六个工作台贡献（`core.data` 数据命令/Ribbon/状态栏、`core.dataset` 文本模型内容来源（dataset/file/stream/serial）、`core.dataTable` 数据表格编辑器、`core.dataFileViewer` 数据文件只读查看器、`core.dataLoad` 数据源打开/来源画廊/加载进度、`core.dataExplorer` 数据集树）外加格式发现 `core.dataLoad.formats`；摄取链（读文件→按后缀/嗅探选解析器→扇出落库）复用 `ps_context`/`ps_parser_core` 与内置解析器。`recording` 未接回：其录制接缝依赖 AppContext，源码不在仓内。`toolbox` 与其他业务包暂保留源码，接回时按各自契约改造。

## 边界

- `src/minimal` 不出现业务 id、不 include 业务头、不链接业务包。
- `src/plotscope/workbench/contrib` 是普通贡献，没有 `ExtensionDescription`、`activationEvents`、`contributes` 集中清单。
- `src/plotscope/toolbox` 是官方内置 Extension，必须有扩展描述和贡献清单，随宿主编译。
- `src/plugin` 是第三方扩展，只走运行时扫描、C ABI 和 uischema。

### 设置（preferences）贡献文件

`workbench.editor.settings2` 设置编辑器按下述文件落位（对位 VSCode 1.148.0，见
[对位表](../docs/design/vscode-alignment.md)）；按 A–I 九项 1:1 对齐后清单：

- `minimal/workbench/contrib/preferences/browser/`：
  `preferences.contribution.{h,cpp}`（命令族 id/target 解析 + EditorPane 注册）、
  `settingsEditor2.{h,cpp}`（EditorPane 身份 + viewState）、
  `settingsWidgets.{h,cpp}`（校验/搜索/TOC/虚拟化渲染/默认值）、
  `settingsTreeModel.h`（虚拟化数据账本）。
- `minimal/workbench/services/preferences/common/preferencesEditorInput.h`：设置页独立输入类
  （对位 `preferencesEditorInput.ts` 的 `SettingsEditor2Input`）；`preferencesModels.h`：设置页数据模型
  `Settings2EditorModel`（对位 `preferencesModels.ts`）。
- `minimal/workbench/services/preferences/common/preferencesValidation.{h,cpp}`：值校验器
  （string pattern / number 区间 / enum / 类型，对位基准 createValidator；命名空间 `workbench`）。
- `minimal/workbench/browser/editor.{h,cpp}`：`IEditorPaneRegistry` / `EditorPaneDescriptor`
  契约——设置页经此注册面打开，`CustomTextEditorProvider` 面保留其他编辑器（两套并存）。
- 测试：`tests/test_settings_validation.cpp`、`test_settings_search.cpp`、
  `test_settings_tree_model.cpp`、`test_editor_pane_registry.cpp` 及 `test_settings_qtest.cpp`。
  本仓无独立的 `SettingsEditorInput` 子类，复用通用 `IResourceEditorInput`。

## 详细文档

开发步骤、架构说明和设计记录入口见 [docs/develop/README.md](../docs/develop/README.md)。
