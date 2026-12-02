# PlotScope src

PlotScope 是一个 Qt/C++ 桌面工作台。壳负责区域、页签、命令、通知、设置和编辑器宿主，业务通过贡献或扩展接入。参考模型固定在 VSCode `1.148.0`，但不引入 Node / Electron；ADS 负责停靠，SARibbon 负责顶部 ribbon。

`src/minimal` 是通用最小工作台，可独立发布、可复用于其他应用。它不认识 PlotScope 业务，也不允许 include 任何业务头文件。

## 目录

- `minimal/`：通用工作台壳，只做工作台本身。
- `contrib/`：普通 Workbench Contribution，随产品目标编译。
- `toolbox/`：官方内置 Extension，随宿主编译，不动态扫描。当前是 legacy。
- `plugin/`：第三方 Extension 的规划目录，运行时扫描加载。当前尚未建立。

`3rdparty/` 是 vendored 第三方库；Rust 数据平面在 `contrib/data/common/dataset/kernel/`，只经 C ABI 进入。

## 三种接入方式

**普通贡献**：跟产品一起编译，不伪装成扩展。初始化时自己声明视图、编辑器和命令，退出时自己撤销。

**官方内置扩展**：有完整的扩展描述和贡献清单，由宿主直接编译、链接和激活，不走运行时扫描。

**第三方扩展**：按目录扫描、加载动态库。数据通过 C ABI，贡献通过工作台贡献接口，界面通过 uischema，不改壳源码。

三类不混用：普通贡献不装成扩展；内置扩展不靠扫描；第三方扩展不反向依赖壳内部。

## 当前状态

当前只构建最小工作台、`contrib/scripting` 和 `contrib/examples/hello`。最小产物不带业务，完整产品只多带 scripting。`toolbox` 与其他业务包暂保留源码，接回时按各自契约改造。

## 边界

- `src/minimal` 不出现业务 id、不 include 业务头、不链接业务包。
- `src/contrib` 是普通贡献，没有 `ExtensionDescription`、`activationEvents`、`contributes` 集中清单。
- `src/toolbox` 是官方内置 Extension，必须有扩展描述和贡献清单，随宿主编译。
- `src/plugin` 是第三方扩展，只走运行时扫描、C ABI 和 uischema。

## 详细文档

目录归属、依赖矩阵和层规则见 [docs/develop/architecture-design.md](../docs/develop/architecture-design.md) 第 11 节。

工作台机制、启动链路和设计决策见 [docs/develop/architecture.md](../docs/develop/architecture.md)；完整的机制、目录归属与决策记录见 [docs/develop/architecture-design.md](../docs/develop/architecture-design.md)。

物理目录树与 VSCode 对位见 [docs/develop/src-layout.md](../docs/develop/src-layout.md)。
