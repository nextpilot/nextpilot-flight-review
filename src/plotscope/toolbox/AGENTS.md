# AGENTS.md · src/plotscope/toolbox

`src/plotscope/toolbox` 是 **官方内置 Extension** 层。目标是按领域组织随宿主一起编译、链接的内置扩展。

## 契约

- 登记：`ExtensionService::registerBuiltinExtension(description, factory)`；工厂返回 `IWorkbenchContribution`。
- 描述：`ExtensionDescription`，带 `identifier`、`version`、`isBuiltin=true`、`dependencies`、`activationEvents`、`contributes`。
- 声明：`contributes` 是纯数据（`commands`、`views`、`customEditors`、`configuration`、`colors` 等），由 `ExtensionService` 按 owner 绑定；不在 `initialize()` 里重复挂声明。
- 装载：随宿主编译 / 链接，不做运行时目录扫描，不 dlopen 自己的包。
- 保留前缀：`core.*` / `app.*` 只给内置扩展；外部扩展使用会被拒。

## 当前现状

- 默认全量编译（`PS_WORKBENCH_ONLY=OFF`）编入全部领域包；工作台模式（`PS_WORKBENCH_ONLY=ON`）按「只编 minimal 相关代码」的定义整段跳过构建。
- 保留有价值的两层：**格式声明层**（`*FormatParser`：`id` / `suffixes` / `schema` / `probe`）与 **SPI 解析执行层**（字节→批）。旧 `Pack` 机制（`workbench::Pack` / `PS_REGISTER_PACK`）依赖已删的旧装配层，已删除，不恢复。
- 领域包 `common` / `autopilot` / `automotive` / `robotics` / `gnss` 已改造接入；当前解析实现走 SPI 自注册（`PS_REGISTER_PARSER` / `ParserService::registerParser`），尚未迁到 `registerBuiltinExtension` 清单形态，故契约里 `TOOLBOX_LEGACY` 为真、守卫跳过 Extension token 判定。
- 新增或修改解析器按格式声明层 + SPI 执行层两层写，不恢复旧装配层（`Intent` / `ExtensionRegistry` / `App` / `Pack`）；何时迁到 `registerBuiltinExtension` 是另案，不在本轮。

## 边界

- 领域包之间不互相 include、不互相链接；只经工作台契约协作。
- 不直接碰 `MainWindow`；UI 入口走 `contributes`，运行层 provider 由自己的 `initialize()` 注册。
- 数据面走 C ABI，不把 Rust 类型或 kernel 头扩散到 UI。
- 第三方扩展不属于这里：它走 `registerExtension` + 运行时扫描，住在 `src/plugin`（规划中）。
