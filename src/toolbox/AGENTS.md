# AGENTS.md · src/toolbox

`src/toolbox` 是 **官方内置 Extension** 层。目标是按领域组织随宿主一起编译、链接的内置扩展。

## 契约

- 登记：`ExtensionService::registerBuiltinExtension(description, factory)`；工厂返回 `IWorkbenchContribution`。
- 描述：`ExtensionDescription`，带 `identifier`、`version`、`isBuiltin=true`、`dependencies`、`activationEvents`、`contributes`。
- 声明：`contributes` 是纯数据（`commands`、`views`、`customEditors`、`configuration`、`colors` 等），由 `ExtensionService` 按 owner 绑定；不在 `initialize()` 里重复挂声明。
- 装载：随宿主编译 / 链接，不做运行时目录扫描，不 dlopen 自己的包。
- 保留前缀：`core.*` / `app.*` 只给内置扩展；外部扩展使用会被拒。

## 当前现状

- `src/toolbox` 是 legacy 源码：`PS_WORKBENCH_ONLY=ON` 时整段跳过构建；`PS_WORKBENCH_ONLY=OFF` 在 configure 期直接 `FATAL_ERROR`。
- 当前**禁止新增功能代码**。接回某个领域包时，一次只接一个：先按本契约改造，再移出 `src/CMakeLists.txt` 的跳过段，补测试并跑绿，不恢复旧装配层。
- 已存在的 `common` / `autopilot` / `automotive` / `robotics` / `gnss` 是历史领域目录，不代表已接入。

## 边界

- 领域包之间不互相 include、不互相链接；只经工作台契约协作。
- 不直接碰 `MainWindow`；UI 入口走 `contributes`，运行层 provider 由自己的 `initialize()` 注册。
- 数据面走 C ABI，不把 Rust 类型或 kernel 头扩散到 UI。
- 第三方扩展不属于这里：它走 `registerExtension` + 运行时扫描，住在 `src/plugin`（规划中）。
