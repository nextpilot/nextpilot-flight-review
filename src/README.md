# PlotScope src

PlotScope 是一个 Qt/C++ 桌面工作台。壳负责区域、页签、命令、通知、设置和编辑器宿主，业务通过贡献或扩展接入。参考模型固定在 VSCode `1.148.0`，但不引入 Node / Electron；ADS 负责停靠，SARibbon 负责顶部 ribbon。

`src/minimal` 是通用最小工作台，可独立发布、可复用于其他应用。它不认识 PlotScope 业务，也不允许 include 任何业务头文件。

## 目录

- `minimal/`：通用工作台壳，只做工作台本身。
- `contrib/`：普通 Workbench Contribution，随产品目标编译。
- `toolbox/`：官方内置 Extension，随宿主编译，不动态扫描。当前是 legacy。
- `plugin/`：第三方 Extension 的规划目录，运行时扫描加载。当前尚未建立。

`3rdparty/` 是 vendored 第三方库；Rust 数据平面在 `contrib/dataload/common/dataset/kernel/`，只经 C ABI 进入。

## 三种接入方式

**普通贡献**：跟产品一起编译，不伪装成扩展。初始化时自己声明视图、编辑器和命令，退出时自己撤销。

**官方内置扩展**：有完整的扩展描述和贡献清单，由宿主直接编译、链接和激活，不走运行时扫描。

**第三方扩展**：按目录扫描、加载动态库。数据通过 C ABI，贡献通过工作台贡献接口，界面通过 uischema，不改壳源码。

三类不混用：普通贡献不装成扩展；内置扩展不靠扫描；第三方扩展不反向依赖壳内部。

## 当前状态

工作台模式构建最小工作台与五个贡献：`scripting` / `examples/hello` / `protocol` / `plot` / `dataload`，外加内置编辑器 `ps_editor_scintilla`（Scintilla 文本编辑器，已从 contrib 归位 `src/minimal/editor/browser/{widget,contrib}/scintilla/`，属 minimal 内置编辑器而非业务贡献）。最小产物不带业务。`plotscope`（GUI）链接 scripting/protocol/plot/dataload 四个贡献与 `ps_editor_scintilla`；`plotscope-cli`（headless）链接 scripting/protocol/plot/dataload 四个（内置编辑器属 GUI，CLI 不链）。`examples/hello` 仅编入库、未链入产品。`dataload` 提供进程级数据中枢、六个工作台贡献（`core.data` 数据命令/Ribbon/状态栏、`core.dataset` 文本模型内容来源（dataset/file/stream/serial）、`core.dataTable` 数据表格编辑器、`core.dataFileViewer` 数据文件只读查看器、`core.dataLoad` 数据源打开/来源画廊/加载进度、`core.dataExplorer` 数据集树）外加格式发现 `core.dataLoad.formats`；摄取链（读文件→按后缀/嗅探选解析器→扇出落库）复用 `ps_context`/`ps_parser_core` 与内置解析器。`recording` 依赖已删除的 AppContext 录制接缝，源码已物理删除（铁律不支持）。`toolbox` 与其他业务包暂保留源码，接回时按各自契约改造。

## 边界

- `src/minimal` 不出现业务 id、不 include 业务头、不链接业务包。
- `src/contrib` 是普通贡献，没有 `ExtensionDescription`、`activationEvents`、`contributes` 集中清单。
- `src/toolbox` 是官方内置 Extension，必须有扩展描述和贡献清单，随宿主编译。
- `src/plugin` 是第三方扩展，只走运行时扫描、C ABI 和 uischema。

## 详细文档

开发步骤、架构说明和设计记录入口见 [docs/develop/README.md](../docs/develop/README.md)。
