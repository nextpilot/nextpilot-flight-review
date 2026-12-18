# plotscope/platform

本目录**现在只有这份说明：没有代码，没有 `CMakeLists.txt`，不参与构建**。

## 为什么立一个空层

`plotscope` 按与 VSCode 同构的层序排：`base → platform → dataengine → workbench`（`toolbox` 与 `workbench` 平级，是内置扩展）。
层先行是为了让"这段代码该放哪"有唯一答案；但**空壳 target 不算干活**，所以这里先只放判据与清单，等第一件契约真正抽出来再挂 `CMakeLists.txt`、接进构建。

现在空着的原因很具体：数据侧的运行时桥（FFI 句柄）、落盘位置、线程、字节读取，眼下全都直接写在 `dataengine` 里，一条契约都没抽过。抽的时候才立层，立层必须同时有**真内容**和**消费者**。

## 判据

**认识进程与磁盘，不认识数据格式。**

签名里不许出现 `Dataset` / `DatasetTable` / schema / 解码帧，只许 URI、字节、不透明句柄 id、事件名。

反向判据一句话：**换掉数据集，这段代码还能原样复用吗？**

- 能，且连磁盘都不碰 → `base`
- 能，但要碰进程或磁盘 → `platform`（本层）
- 不能，得知道数据集长什么样 → `dataengine`
- 只有在用户面前才成立（页签、命令、视图）→ `workbench`

## 将来放什么

| 契约                     | 内容                                                                                  | 第一个消费者                                                           |
| ------------------------ | ------------------------------------------------------------------------------------- | ---------------------------------------------------------------------- |
| `IRuntimeService`        | 外部运行时（Rust kernel）的句柄分配释放、Rust→C++ 事件派发、数据面工作线程与取消/超时 | `dataengine/common/model` 的内核封装改注入；`ingest` 改走它取线程      |
| `IDatasetStorageService` | 数据集缓存目录、派生表 spill、临时文件生命周期与清理                                  | 缓存与派生表落盘那件事                                                 |
| 字节获取与目录监听       | 打开/分块读字节、目录变更通知                                                         | `dataengine/ingest`（现直接 `QFile`）、`.psproto` 目录（现靠全量重扫） |

## 明确不放在这里

- **解析器 SPI**（`PS_REGISTER_PARSER` / `ParserProviders` / `IByteSource`）：出入参是"字节 → 解码帧 → 数据集批"，认识数据集，属 `dataengine/common/parser`（对位 VSCode `editor/common/languages.ts`，provider 接口随引擎）。
- **`.psproto` 协议目录**：要 storage + 文件监听 + 通知，且要被协议页签与 toolbox 共用，属工作台级服务 `workbench/services/protocol`。
- **数据集的模型与服务契约**：`IDataEngineService` / `IDatasetResolverService` / schema 属 `dataengine/common/services`，属引擎，不上提。

platform 只提供它们脚下的机制：读字节、监听目录、给线程。

## 立层时的完成口径

1. 层内有真实契约头 + 至少一个实现；
2. 至少一个现成调用点改成注入（不是新写一个没人用的服务）；
3. 接进构建（`plotscope/CMakeLists.txt` 里 `add_subdirectory(platform)`），抬头注释同步；
4. 可见性守卫加 `@plotscope-platform` 变量与规则：`platform` 只许引 `@plotscope-base` 与骨架 `base` / `platform` 的 common 层，`dataengine` 与 `workbench` 不许反向被引。
