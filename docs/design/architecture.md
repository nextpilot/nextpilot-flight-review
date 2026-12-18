# PlotScope — 架构

> **本文是机制设计与目录归属的权威说明。** 目录放哪、能依赖谁以文中的单元划分与目录归属为准；人类阅读入口见 [`src/README.md`](../../src/README.md)。
>
> **现行实现基线**：VSCode `1.148.0`（tag `1.148.0`，commit `661626d0e72f97806550790a98fb87116c9db825`，2026-11-25）。
> 宿主是 Qt/C++，不引入 Node / Electron，不实现 JS extension host。`src/minimal` 是可独立发布、可复用于其他应用的通用最小工作台，不认识 PlotScope 业务。
> 工作台壳在 `src/minimal`；Workbench Contribution 在 `src/plotscope/workbench/contrib`；官方内置 Extension 在 `src/plotscope/toolbox`（默认全量编译编入，`PS_WORKBENCH_ONLY=ON` 时跳过）；第三方 Extension 规划在 `src/plugin`。
> ADS 承载 docking、SARibbon 承载顶部 ribbon，保持现有实现，不按 VSCode 的 grid/titlebar 替换。
>
> **文档状态**：只写当前机制与现状；尚未接回构建的业务设计在各节就地标注「未实现」，不当作现状引用。
>
> 边界由 configure 期守卫强制，判据分两处：目录可见性与业务登记面在 `tools/ci/architecture-visibility.toml`（词汇是源路径），链接面在 `cmake/WorkbenchLinkGuard.cmake`（词汇是 target）。规则只加严，不为绕过而加豁免。

---

## 0. 现状速览

本节先给当前可构建系统的结构、启动链路和基本约定；机制设计与决策见后文。

### 目录

```text
src/
├── minimal/           通用最小工作台，可独立发布
│   ├── base/          通用基础设施
│   ├── platform/      平台服务（commands/configuration/instantiation/workspace/…）
│   ├── workbench/     Workbench、Parts、Layout、工作台服务与内置贡献
│   └── code/          GUI 与 CLI 入口
├── plotscope/          PlotScope 产品树，层序与 minimal 同构
│   ├── base/          纯机制（Result、错误码表）
│   ├── platform/      数据侧基础服务契约（运行时桥 / 落盘 / 字节与监听）；当前是空层，只有说明
│   ├── dataset/       数据模型引擎（对位 editor）：common/{model,parser,uischema,transform} + ingest + recording
│   ├── workbench/     工作台装配：common/ 渲染件 + contrib/<包> 业务贡献
│   └── toolbox/       官方内置 Extension（与 workbench 平级；默认全量编译编入，工作台模式跳过）
├── plugin/            第三方 Extension（规划，尚未建立）
└── 3rdparty/          vendored 第三方源码
```

`src/minimal` 不认识 PlotScope 业务，不 include 业务头，可整目录复用于其他应用。业务只能通过 Contribution 或 Extension 接入。

### 依赖

`src/minimal` 内部只允许 `code → workbench → platform → base` 向下依赖。`src/plotscope/workbench/contrib` 作为业务包只直接链 `ps_minimal` 公开面，不链 `ps_workbench_browser`，包与包之间不互相 include 或链接。`src/plotscope/toolbox` 与 `src/plugin` 按 Extension 契约接入，不反向依赖壳内部。

各目录归哪个单元、能依赖谁、完整依赖矩阵不在这里展开。include 面与登记面的机器规则在 `tools/ci/architecture-visibility.toml`，configure 与 `tools/ci/check-architecture-visibility.py` 都从它取数；链接面判据在同目录的 `cmake/WorkbenchLinkGuard.cmake`。

### 启动与数据流

```text
gui_main
  └─ Workbench::startup()
       ├─ 登记内置 Extension 与 Workbench Contribution
       ├─ 扫描 --extensions-dir 的外部 Extension
       └─ ExtensionService 激活并绑定 contributes
  └─ Workbench
       ├─ Layout（ADS）与 Parts
       ├─ 命令面板与快速访问
       └─ 设置编辑器
```

编辑器打开链路：视图或命令产生 `IResourceEditorInput` → `EditorService` 按 `viewType` 找 `CustomTextEditorProvider` → provider 建编辑器并挂到 `EditorPart`。工作台不认业务文档类型。

设置链路：owner 只声明 configuration 属性；`ConfigurationService` 合并默认值、用户值和 workspace 值并落盘；`SettingsEditor2` 只渲染和写回，不持有产品策略。

功能单元分 Workbench Contribution、官方内置 Extension 和第三方 Extension 三类。登记面、清单和生命周期见[扩展注册与贡献机制](../develop/extension-registration.md)，这里不再重复。

### 核心约定

- **命令**：命令 id 稳定，声明走 `ICommandService` / `MenuRegistry`，不另立 provider。
- **配置**：属性元数据扁平声明，user/workspace scope 由壳持久化，owner 不直接写文件。
- **编辑器**：中央区按 `CustomTextEditorProvider` + `IResourceEditorInput` 接入；内置文本编辑器只做查看、修改、保存，不做 LSP、补全、符号表。
- **产品身份**：只来自 `ProductConfiguration`；壳内无产品常量、无产品分支。
- **可见性**：`when` 表达式固定在 Shell / Panel / View 三层，另加 overlay。

## 1. 目标

做一款**数据 / 绘图 / 分析**软件，支持脚本、CLI、UI 交互。

一条典型流程贯穿全软件：

```text
打开数据文件或流（可同时多个）→ parse 解析 → 数据给 Rust
                                    → 分析从 Rust 取数 → 绘图 → 出报告
```

下面每一条架构决策，都由这条流程或你列出的六条需求推出。

## 2. 需求 → 架构约束

下表是从需求推出的架构约束。约束本身仍然成立，具体载体分散在贡献、单元划分、命令分发三类机制里。

| 你的需求                                     | 架构约束                                             | 推论                                                         |
| -------------------------------------------- | ---------------------------------------------------- | ------------------------------------------------------------ |
| (1) modules 是模块，是工具**不懂业务**       | 模块只提供**机制 + 插槽**，不含任何领域判断          | "画什么曲线"不是 plot 模块的事，是扩展的事                   |
| (1) 增一个 module 不改其他代码               | 模块**静态自注册**，宿主遍历装载                     | 宿主/App 不出现任何具体模块类名                              |
| (1) modules 相对独立                         | 模块之间**不互相 include**，只经契约通信             | 模块可单独装卸、单独测试                                     |
| (2) extension 是知识库                       | 贡献类型**开放字符串**，扩展是聚合单位               | 加一类知识 = 新接口 + 注册槽，不改 core 枚举                 |
| (2) 增一个扩展不改其他代码                   | 扩展**静态自注册**进包表                             | 同上                                                         |
| (3) 百万千万级数据                           | 数据本体**只在 Rust**；一切取数**有界**              | C++ 永不物化全量；绘图内存 = O(像素宽)                       |
| (4) SARibbon + ADS                           | 外壳**只做绑定**，不自研 ribbon、docking             | 第三方组件负责结构与交互，宿主只提供插槽数据                 |
| (4) ps 数据 UI 管理与呈现                    | 数据浏览与绘图是**两个独立模块**                     | 数据集浏览 ≠ 绘图渲染                                        |
| (5) 同时打开多个数据源                       | **Source 是一等对象**，有 id 与独立生命周期          | 数据源 ≠ 数据集；多源对比 = 多 dataset id                    |
| (5) plot 页面直接交互                        | View 是**可插拔类型**，交互框架由模块提供            | 12 种视图不必塞进一个 3800 行类                              |
| (5) 分析掌握知识                             | 分析的**算法来自扩展**，模块只调度                   | "算什么"是知识，"怎么跑"是机制                               |
| (5) 脚本掌握自动化                           | 脚本经**同一意图管道**，可录制可回放                 | GUI 操作与脚本调用等价                                       |
| (6) 录制与回放，**同时录多种格式、多种后端** | 录制 = **格式 × 后端** 的正交组合，两个独立注册表    | 一路录制 = (raw\|mcap, file\|udp, 端点)；多路 = 多个组合实例 |
| 数据源是广义完整的                           | 三段聚合成一个 **DataSource 运行时实例**             | 但聚合的是**绑定关系**，资产（解析器）仍全局共享             |
| 解析：**单前端 + 多解析器**                  | 绑定语义是**扇出**不是分流；`topic` 降级为可选过滤器 | 同一份字节同时喂给 N 个解析器，各产独立数据集                |
| app 统一管理 dataset/setting                 | 每个进程级服务**只有一个持有者**，组合根统一装配     | 模块取状态走 `ServicesAccessor` 注入，不认全局门面           |
| UI 只是显示                                  | 进程级类型**绝不含 QWidget / GUI 专属类型**          | CLI 保持纯 Core（ldd 验证无 libQt6Widgets）                  |

## 3. 核心抽象：DataSource（来源 + 解析绑定 + 数据集）→ 消费者

```text
   ┌──────────────┐   原始字节    ┌──────────┐   结构化批   ┌──────────────┐
   │   Source     │ ───────────▶ │  Parser  │ ──────────▶ │   Dataset    │
   │  数据源       │              │  解析器   │             │   数据集      │
   │              │              │          │             │              │
   │ 有 id、有状态 │              │ 纯转换    │             │ Rust typed 表 │
   │ 文件/流/实时   │              │ 不认存储  │             │ 唯一数据形态  │
   │ 可录可放      │              │ C ABI    │             │              │
   └──────────────┘              └──────────┘             └──────┬───────┘
          ▲                                                       │
          │ 录制/回放（字节级）                                      │ 只认 id + 时间窗
          └───────────────────────────────────────────────────────┤
                                                                  ▼
                                        ┌────────────┬────────────┬────────────┐
                                        │   View     │  Analysis  │   Report   │
                                        │   绘图      │   分析      │   报告      │
                                        └────────────┴────────────┴────────────┘
```

### 3.1 DataSource —— 广义完整的数据源（三段聚合）

需求原文：「一个广义完整的 datasource，一般是包含文件或者流 + parser + dataset」。

**架构判断**：这三段确实聚合成一个用户面对的概念，但**聚合的是"运行时绑定关系"，
不是"资产归属"**。三者的复用粒度不同：

|                     | 是什么         | 复用粒度                        | 归属                            |
| ------------------- | -------------- | ------------------------------- | ------------------------------- |
| **Parser**          | 知识资产       | 全进程一份，可被 N 个数据源共享 | 注册表（extension 提供）        |
| **RecordingFormat** | 机制选项       | 同上                            | 注册表（官方内置 + 插件可注册） |
| **Dataset**         | 产物           | 被分析/绘图多方引用             | 仓库（Rust 拥有）               |
| **DataSource**      | **运行时实例** | 一次打开 = 一个实例             | 运行时登记表                    |

于是：用户操作层面是统一的（打开一个数据源 → 立刻可用），
但它内部持有的是**对共享资产的引用**，而非资产副本——
同一份 ULog 解析逻辑被 N 个数据源共享，状态互不干扰（解析器实例是每次打开时新建的）。

```cpp
struct DataSourceInfo {
    int id;                        // 稳定标识；多源并存靠它区分
    QString name, origin;
    SourceKind kind;               // File / Stream / Live / Replay
    SourceState state;             // Opening / Streaming / Paused / Closed / Error
    QString error;
    qint64 bytesTotal, bytesRead;

    bool replayable;               // 原始流可被重放

    // 录制只是配置
    bool recordEnabled;            // 是否需要录制
    QString recordFormatId;        // 选哪种格式（raw/mcap/插件自定义）
    QString recordPath;

    QVector<ParserBinding> parsers;// 通道 → 解析器绑定（可多路）
    QVector<int> datasetIds;       // 该源解析出的数据集
};
```

**三段就绪是渐进的**，这正是 sniff 存在的意义：

```text
刚打开      → 只有 ① 来源（还不知道是什么格式）
嗅探/选定后 → ① + ②（知道用谁解析了）
解析后      → ① + ② + ③（拿到了数据）
```

**按通道绑定解析器**：一个广义数据源里可能有多条语义不同的字节流
（MAVLink 链路有遥测与指令、CAN 总线有多个报文 ID、MCAP 录制文件每个 channel 是独立话题），
所以「源 → 解析器」不是一对一，而是**按通道的一对一**。

### 3.2 Parser —— 解析器（纯转换）

```c
/* C ABI：任意语言可实现，可放进 .so/.dll。当前 PS_PARSER_ABI_VERSION = 2 */
typedef struct PsParserVtable {
    uint32_t abi_version, struct_size;
    void *(*create)(void);  void (*destroy)(void *ctx);
    int32_t (*sniff)(void *ctx, const uint8_t *data, uint32_t size);
    int32_t (*feed)(void *ctx, const uint8_t *data, uint32_t size,
                    const PsParserSink *sink, PsError *err);
    int32_t (*finish)(void *ctx, const PsParserSink *sink, PsError *err);
    void  (*reset)(void *ctx);
    /* v2 尾部槽（按 struct_size 判定；无参数解析器可留空）：
     * create 后、feed 前调用一次，把宿主收集的 JSON 键值对参数交给解析器。
     * 解析器只取自己 schema 声明的参数，不读全局。 */
    int32_t (*configure)(void *ctx, const char *opts_json, PsError *err);
} PsParserVtable;
```

> **为什么升 v2**：v1 没有配置入口，解析器拿不到意图里的参数（CSV 分隔符、协议模板路径等），
> 只能读全局——破坏单测、重放与多实例隔离。v2 把 `configure` 升为正式语义槽：
> C++ 基类是普通虚函数 `configure(const QJsonObject&)`，C 插件走上面的可选尾部槽传 JSON 键值对，
> 两形态语义一致。`abi_version` 管"是否接受 v2 语义"，`struct_size` 管"这个 vtable 是否实现该槽位"，
> 两者正交（无参数解析器可合法留空 configure）。版本升级是硬切换，v1 解析器需重编到 v2。

职责边界（这是本设计的核心）：

| 角色               | 做什么                                  | 不做什么                                     |
| ------------------ | --------------------------------------- | -------------------------------------------- |
| **Parser**         | 字节 → 结构化批                         | 不读文件、不写存储、不认识宿主、不管生命周期 |
| **调用者（宿主）** | 喂字节、收批、决定批去哪（Rust / 其它） | 不关心字节怎么解析                           |

收益：同一份 ULog 解析器既能读文件、也能读串口/网络流；解析器可独立单测；
结果归宿由调用者决定，解析器不绑定 Rust。

**批结构与 Rust `append_frame`**
入参同构，落库零转换。格式解析器实现（`plotscope/toolbox/<域>/<格式>/XxxParser.{h,cpp}`）
协议算法**原样复用**，只把"产出端"从"自己建 Dataset"改成"通过 sink 吐批"。

#### 两类解析器，不要混

|          | 数据摄取 Parser（上文）                          | 协议检查器 IMessageParser（新增）                                                 |
| -------- | ------------------------------------------------ | --------------------------------------------------------------------------------- |
| 接口形态 | 纯 C ABI vtable（`ps_parser_spi.h`）             | C++ 接口类 `IMessageParser`（内置）+ C ABI 镜像 `ps_message_parser_spi.h`（插件） |
| 产出     | `PsFrameBatch` 数值批 → Rust Dataset → 画图/分析 | `DecodedFrame` 可读字段树 → 协议检查对话框                                        |
| 消费者   | `IngestPipeline` → `data.load`                   | 专用协议对话框（`modules/protocol/gui/ProtocolInspectorDialog`），不产 Dataset    |
| 用途     | 大数据绘图/分析主通路                            | 逐帧看字段/枚举/校验，协议调试                                                    |

- 为什么检查器是 **C++ 接口类**：它带 Qt 数据（`QVariant` 字段），且要"继承一个接口类、自述元数据"——
  继承 + 自述是 C++ 侧的自然形态。外部 C/Rust 插件仍走 C ABI 镜像 vtable，两者汇入同一注册表，
  宿主无感。**反例**：若把 C ABI vtable 删掉只留 C++ 类，外部 `.so` 协议插件永久进不来
  （C++ 虚表跨不了 dll 边界）——故镜像保留。
- **自述四要素**（对话框零改代码即可列新协议）：`protocolName()` 协议名、`domain()+usage()`
  使用范围（领域分类 + 人读用途）、`supportedTransports()` 支持的 transfer 协议
  （复用 `MessageTransport` id，与 `IByteSource`/`RecordingBackend` 对齐）、`configSchema()` 可配置参数
  （与 `IFormatDriver::importSchema` 同构的 JSON 字段描述）。
- **生命周期**：`create → configure(params) → parse → destroy`。`configure` 是普通虚函数，
  默认把参数快照存进受保护 `m_params`；派生类只用 `param(key, default)` 读取
  （支持 `time.mode` 点分嵌套）。**硬约束：只读 configure 传入的值，禁止读全局**
  （SettingsStore / QSettings / 环境变量 / 固定文件路径）——否则无法单测、无法重放、多实例串味。
  新实现默认用内置模板，换模板只能由宿主经 `database_path` 参数传入。
- 样板：`plotscope/toolbox/gnss/NmeaMessageParser`（继承 + 自述 + configure + parse）。

### 3.3 Dataset —— 数据集（唯一数据形态）

Rust 里的 typed 表集合。C++ 侧只有门面（句柄 + schema 投影 + 有界读取）。
消费者（View/Analysis/Report）**只认 dataset id + 时间窗**，不关心数据从哪来——
于是"多数据源对比"就退化成"一个视图里引用多个 dataset id"。

### 3.4 消费者：View / Analysis / Report

三者都是"从 Dataset 取数 → 产出东西"，但产出物不同：

| 角色         | 产出                   | 机制归谁                                  | 知识归谁                                    |
| ------------ | ---------------------- | ----------------------------------------- | ------------------------------------------- |
| **View**     | 像素 + 交互状态        | plot 模块（画布宿主、交互框架、LOD 取数） | 扩展（具体视图类型：姿态曲线/频谱/地图/3D） |
| **Analysis** | 指标 / 统计 / 频谱结果 | analysis 模块（调度、进度、结果缓存）     | 扩展（算什么：飞行品质、振动指标…）         |
| **Report**   | HTML / PDF / CSV 文档  | report 模块（模板引擎、导出）             | 扩展（报告模板与章节）                      |

> **Report**：
> 它是"分析结果的再呈现"，属于**知识**（模板）而非**机制**。

### 3.5 录制：格式 × 后端的正交组合

需求原文：

> 「数据录制，可以同时录制多种格式（raw，mcap）、多种后端（文件,udp）」
> 「其实就是配置是否需要录制，以及录制格式是什么。官方默认提供了 raw 和 mcap，
> 插件可以定义其他的格式，注册进来就可以选。跟解析格式一样的……」

**架构判断**：录制有两个**正交**的维度，各自独立注册：

|            | 格式 RecordingFormat              | 后端 RecordingBackend         |
| ---------- | --------------------------------- | ----------------------------- |
| 回答什么   | 字节**长什么样**（容器结构）      | 字节**送到哪**（投递方式）    |
| 内置       | raw（裸字节流）/ mcap（消息容器） | file（本地文件）/ udp（组播） |
| 注册表     | `RecordingFormatRegistry`         | `RecordingBackendRegistry`    |
| 插件可扩展 | 是                                | 是                            |

于是**一路录制 = (格式, 后端, 端点)**：

```cpp
struct RecordingTarget {
    QString formatId;    // raw / mcap / 插件自定义
    QString backendId;   // file / udp  / 插件自定义
    QString endpoint;    // 文件路径或 "host:port"
    bool enabled = true;
};
```

而一个数据源持有**一个 RecordingTarget 列表**——所以"同时录多种格式、多种后端"
不是特例分支，而是两个独立注册表的自然组合结果：

```text
{raw,  file, "/tmp/a.raw"}
{mcap, file, "/tmp/a.mcap"}
{raw,  udp,  "239.0.0.1:5600"}     ← 三路同时工作，互不干扰
```

实现上，成帧器与输出端彻底解耦：

```text
Recorder（组合层）
  ├── 成帧器（格式侧）: RawRecorder / McapRecorder  —— 决定字节长什么样
  └── 输出端（后端侧）: FileSink / UdpSink            —— 决定字节送到哪
```

`raw→file` 与 `raw→udp` 走**同一条成帧逻辑**；`mcap→file` 与 `mcap→udp` 也是。
这正是"格式 × 后端正交"在代码里的体现。

一份录制包含三样东西：

```text
① 字节（消息体）   ② 通道/topic 归属   ③ 时间戳
```

raw 与 mcap 的差别只在**②③如何编码**；①都是原始字节——
因此**回放一定等价于原始**：同一批字节喂给同一组解析器，结果一致。
这就是录制的全部意义（确定性）。

| 格式 | 通道结构         | 按时间定位          | 适用                            |
| ---- | ---------------- | ------------------- | ------------------------------- |
| raw  | 无               | 否                  | 单通道源，最简单通用            |
| mcap | schema + channel | 是（有 chunk 索引） | 多通道源，需按 topic 选择性回放 |

**归属层**：录制是 app 的**机制**，不是领域知识——所以 raw/mcap 由 app 官方提供，
插件可定义自己的格式注册进同一张表。与解析格式同构，但注册表分开。

### 3.6 进程级运行态：不设 AppContext / AppSession

需求原文：「app 具备统一的 settings 管理」「ui 支持重启恢复之前的状态」，以及「是不是应该
创建一个 appcontext 或者 appsession 的类，持有 app 进程中的数据」。

**裁决：两个都不建**，进程级状态由具体服务持有、组合根装配：

1. **会话级状态已有承载**。「当前打开哪些源、布局如何」由 `SettingsStore` 的 Workspace
   作用域表达，不新增第二个持有者。
2. **多门面 = 上帝类**。让 `App` 持 repo/recorder、宿主对象持 settings、注册表走全局静态，
   会让模块取数据走一条路径、取设置走另一条，两种持有方式并存。每个服务只有一个持有者更
   可靠：`DatasetService` 归 `DataWorkbenchContribution`，组合根 `Workbench` 负责装配。
3. **进程级类型绝不包含 QWidget 或 GUI 专属类型**。CLI 与 GUI 共用同一份进程状态，混进
   GUI 类型就污染 CLI 依赖树，「纯 Core」承诺失效（`ldd` 验证无 `libQt6Widgets`）。
4. **不建 `AppSession`**。它的价值来自多实例并存（多窗口 / 多工作区），而「同时打开多个数据
   源」是一个会话里的多个**源**，不是多个会话；没有第二个实例时它只是一层转发。

于是状态分三层，各归其位：

| 层               | 内容                                                                                                                     | 归属                                                         | 判据                                                          |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------ | ------------------------------------------------------------- |
| **进程级运行态** | `DatasetService`（DatasetRegistry / SourceRegistry / DerivedSeriesStore / IngestPipeline / LiveConnections / Recorders） | **`DataWorkbenchContribution` 持有，`Workbench` 组合根装配** | 生命周期 = 进程，与 GUI 无关，可序列化                        |
| 会话级           | （暂不建）多窗口/多工作区                                                                                                | 未来需要时再引入                                             | 需要「多实例并存」才有价值                                    |
| 编译期资产目录   | `ParserService` / `RecordingFormatRegistry` / `RecordingBackendRegistry`                                                 | **保持全局静态**                                             | 靠静态初始化自注册，收进上下文会导致"多 App 实例时重复初始化" |
| GUI 纯展示态     | ribbon 页签 / dock 布局 / 视口缩放 / 曲线高亮                                                                            | **留在 GUI 层**                                              | 不可序列化、CLI 不需要；放上下文会污染 headless               |

装配顺序严格单向：

```text
Workbench（组合根）──▶ DataWorkbenchContribution / ExtensionService ──▶ Part / 编辑器
```

命令执行归 `command::CommandService`，扩展生命周期归 `ExtensionService`，`Workbench` 是唯一
组合根。模块取状态走 `ServicesAccessor` 注入，不认全局门面。

**活动视图是"指针"不是"副本"**：存的是 id（活动源 id / 活动表 / 活动列），
数据始终在仓库里。这让"用户正在看哪个通道"成为**跨前端共享**的运行态——
GUI 点一下通道，脚本随后 query 得到同一答案。

#### 工作区数据源配置：存"配方"，不存"数据"

需求：「数据源的端口、文件、解析器、解析器参数、录制参数、后端、时间轴平移、
衍生数据都属于配置，需要保存到 settings」。落点判断：

- 这八项本质是**一份数据源申请单**的字段——"用什么参数打开哪个源"。它们是**原子**
  的：拆成独立键会出现"文件换了但解析器参数还是上一个源的"错配。故收成一个
  `WorkspaceDataConfig`（`libs/context`），整份作为一个 JSON 块存
  `SettingsStore` 的 **Workspace** 作用域键 `ws/data/sources`。选 Workspace 而非
  Document/App：它是会话可恢复状态，跟随当前工作区但不作为可分享文档分发。
- **衍生数据只存配方**（`DeriveRecipeSpec`：origin + 表 + 列 + 算子 + 参数），
  **不存结果数组**。理由三条：① 结果是百万行，塞进 JSON 是灾难；② 数据只在 Rust，
  settings 里放数组违反内存铁律；③ 配方是可序列化意图，重开时用 `data.derive`
  让 Rust 重算即可。配方用 `sourceOrigin` 而非会话期 `datasetId` 定位通道——后者
  每次打开都可能变，存下来重放就指错了。
- **恢复 = 重放**：`data.workspace.restore` 读配置，对每个源发 `data.load`
  （带 `record=false`，避免把恢复出来的源又当新打开重复记录），对每条配方发
  `data.derive` 重算。数据本体始终在 Rust，settings 全程只有"怎么做"。
- `data.load` 成功即增量记一条申请单；`data.workspace.save` 负责 flush 到磁盘。
- **解析参数已端到端闭环**：导入对话框收集的 `options` JSON 由
  `data.load.pick` → `data.load` 的 `options` 参数 → `loadAndOpen` → `IngestOptions.parserOptions`
  → `IngestPipeline` 调解析器 `configure(ctx, json)` 全链路透传；工作区快照把主解析器的
  `parserOptions` 一并落盘，`data.workspace.restore` 读回并随 `data.load` 重放。
  解析器用内置默认的旧调用不受影响（options 空 = 不 configure）。
- **不进摄取的两类参数**（原文档误列入，澄清）：录制格式×后端属写入侧，归
  `ps_recording` 与 `Recorders`，不在读路径 `data.load`；时间缩放/平移
  （`value_scale`/`value_offset`）属派生 filter 参数，走 `data.derive` 的 params 与配方重放，不在摄取。

---

### 3.7 摄取管道：单前端 → 多解析器扇出 → 多数据集

需求原文：「数据解析，一般只能选择一个前端（文件或流），但是可以选择多种解析器
（因为源，比如 udp 中可能包含多种格式数据），也就是将这份数据同时喂给多个 parse，
出的结果落库 dataset。」

这条需求决定了绑定语义是**扇出**而非分流：

```text
字节流 ──┬──▶ parser A（独立实例 a1）──▶ dataset A
         ├──▶ parser B（独立实例 b1）──▶ dataset B
         └──▶ parser C（独立实例 c1）──▶ dataset C
```

三个要点：

1. **扇出而非分流**：同一份字节喂给所有绑定的解析器，不是"按 topic 分给一个"。
   每个解析器自己 sniff / 识别自己关心的部分——一个 udp 源里可能同时混着
   多种格式（MAVLink 与 GNSS NMEA 交织）。
2. **实例隔离**：每个 (数据源, 解析器) 组合一个独立实例（create/destroy），
   状态互不干扰。被共享的是**解析代码**，不是解析状态。
3. **产出隔离**：每个解析器的帧落到**自己的数据集**，不混表、不互相覆盖。

因此 `ParserBinding` 的语义变了：

```cpp
struct ParserBinding {
    QString parserId;   // 绑定的解析器（扇出的一路）
    QString topic;      // 可选通道过滤（空 = 接收全部）——不再是路由键
    bool active = true;
};
```

落地是 `context::IngestPipeline`：持有通道表，喂字节时扇出给所有活跃通道；
一个解析器报错只记在该通道上并继续其它通道（一个格式坏了不该拖垮整条源）。

**内存纪律**：C++ 侧只保留一个批次缓冲，不物化全量；帧立即 `appendFrame` 进 Rust。
schema 投影的刷新是 O(行数)，因此**只在通道收尾时刷一次**，绝不每批都刷。

#### 3.7.1 三层分工：格式知识 / 宿主策略 / 机制

归并数据通路后，一件事变得清晰：**不是所有"跟数据有关"的东西都属于解析器**。
SPI 解析器的职责被刻意收窄为「字节 → 结构化批」，于是有三类东西分属三层：

| 层           | 归属                           | 具体                                                       | 为什么不在别处                           |
| ------------ | ------------------------------ | ---------------------------------------------------------- | ---------------------------------------- |
| **格式知识** | 解析器（SPI）                  | 协议怎么解、哪些列是数值、时间单位是秒还是微秒、列名从哪来 | 只有格式本身知道                         |
| **宿主策略** | 编排器（`IngestOrchestrator`） | 缓存（内容指纹）、stable id（录制/回放）、表名改写         | 与"这次怎么加载"有关，与"格式是什么"无关 |
| **机制**     | 管道（`IngestPipeline`）       | 扇出、实例隔离、批次缓冲、schema 刷新时机                  | 与内容和策略都无关                       |

三者的接口边界：

- **表名**：解析器只认字节，给不出"这张表叫什么"（CSV 该叫文件名还是 topic？）。
  所以由扩展层**声明**（`IFormatDriver::preferredTableName()`），
  宿主在扇出绑定时转成通道的改名规则（`IngestPipeline::setTableRename()`）。
  只在**单表格式**上声明——多表格式（ULog 的多 topic）的表名由内容决定，宿主不插手。
- **缓存**：粒度是 **(源文件, 解析器)**——因为管道下每个解析器一个数据集，
  缓存的正是"某一路解析出来的数据集"。路径 `<源文件绝对路径>.<解析器id>.psc`。
  命中时**跳过解析**直接还原数据集，省掉的是解析开销。
  **缓存失效与 dataset 身份用同一把内容指纹**：`saveCache/loadCache` 的入参只有
  `contentSha256`，size/mtime 不参与——同长度改写且 mtime 回拨也能识别为内容变化。
  指纹算不出来（流/录制/reload）时宁可重解析，不写也不读缓存。
- **stable id**：`IngestPipeline::bindParser(..., preferredDatasetId)` 在**入仓那一刻**
  就用指定 id，录制/回放时数据集 id 因此不随会话漂移。
- **内容寻址身份（身份与句柄分离）**：`DatasetId`（int）是会话内句柄，
  `Dataset::contentSha256()` 才是跨会话可识别的内容身份。指纹由采样 SHA256 得到
  （`ContentFingerprint.h`：头 8KB + 尾 8KB + 中间 4 个 4KB 窗 + size，读取量恒定 ≤32KB，
  与文件大小无关）——**与文件名/路径/mtime 无关**，只看字节内容。
  `IngestOrchestrator::ingest()` 在缓存检查前按 `(sha, parserId)` 查 `DatasetRegistry::findByContentSha256()`：
  命中即复用同一 id（"换个文件名/复制一份再打开"不再新分配 id），未命中才解析并写入指纹。
  **这把指纹同时是 `.psc` 缓存的失效判据**（见上"缓存"条），身份与新鲜度不再各算一套。
  两个边界须登记：① 采样是"是不是同一份数据"的身份判定，非内容一致性校验——
  内容只在未采样中段改动且 size 不变时指纹不变（严格校验只能全量读，与加载期零大 IO 目标冲突）；
  ② 流来源无稳定字节内容、不计算指纹；`data.reload`（强制重新解析）经
  `IngestOptions::bypassContentDedup` 绕过去重，避免复用旧数据集后被旧源移除删成悬空。

这条分工的价值：**新增一种格式只需写一个解析器**，不必再写一份"读文件 + 缓存 + 入库"的外壳。
外工作台只有一份，在宿主里，天然覆盖所有格式——包括将来从插件进来的格式。

---

### 3.8 数据变换与衍生：两个概念，原始数据零污染

变换与衍生是**两个概念**（设计语义经用户逐条敲定）：

|          | 变换（transform）                                                         | 衍生（derive）                                            |
| -------- | ------------------------------------------------------------------------- | --------------------------------------------------------- |
| 本质     | 非破坏视图：只改值不改字段名                                              | 独立派生字段：生成新字段                                  |
| 归属     | dataset 级配方（`data.transform.set`，settings 持久化）或 plot 级曲线配方 | 派生注册表（`DerivedSeriesStore`，宿主层 `libs/context`） |
| 作用域   | dataset 级对**所有后端**生效；plot 级只影响当前曲线                       | 全后端可读（`data.series` / `plot.channel` 按派生名穿透） |
| 原始数据 | 永不写回                                                                  | 永不写回（不污染 dataset）                                |
| 形态     | SISO：值进值出（op 算子 / 数学表达式 / Lua）                              | SISO（previewFilter）+ MIMO（如 q0-q3→roll/pitch/yaw）    |

关键裁决：**派生注册表下沉 `libs/context`**（由 `DatasetService` 持有）而非 host——`context`
不能反向依赖 host，派生属于"跨前端共享的应用状态"，与源注册表同级。

#### MIMO 派生的时间同步语义（基准轴 + 显式对齐）

`data.derive { filter: "quat_to_rpy", inputs: [w,x,y,z] }` 的多输入时间同步不依赖
"行对齐"假设，统一走**基准轴 + 插值对齐**：

- 基准轴 = **第一个输入的时间轴**；所有其它输入对齐到它，输出与基准同轴。
- 门面 `Dataset::readWindow` 会把 null/NaN 样本**成对剔除**（绘图语义：null 点不画），
  同表各列读出点数因此可能不同——行对齐不可假设，必须显式对齐。
- 同表且轴完全一致（无剔除）走快路径直取；否则插值。时间点完全重合时插值恒等于
  原值，精度无损；跨表不同采样率同理被同一机制覆盖。
- `interp`: `linear`（缺省）/ `step`（前向填充）/ `nearest`；范围外取端点值
  （边界延拓，不产 NaN）。输入元素支持 `"列名"`（用顶层 table）或
  `{table, column}` 对象（跨表；不用限定名字符串——列名本身可能含点，如 `q.w`）。
- 防线：对齐后仍含 NaN 的输入**明确拒绝**（`enan`），绝不静默产出垃圾角度。
- 数学底座：Rust `ps_quat_to_rpy`（数组级 FFI，不写回 dataset），公式对齐
  PJ4 `toolbox_quaternion`。

**插值边界纪律（硬规则）**：插值**只允许出现在派生对齐路径**。绘图与数据出口
（`readWindow` 抽稀、`lodMinMax` 分桶、游标最近样本读数、`data.series`）一律
输出原始样本点——抽稀只丢点不造点，null 点跳过不造点，绝不插值造点，否则
会破坏绘图点的准确性。这与 PJ4 同纪律：其绘图永远画样本点，`atTime` 插值
只用于 formula/marker 查询语义。

**与 PJ4（增量引擎）的对账**：PJ4 的 MIMO 对齐在引擎层 join——精确时间戳交集
（各输入时刻必须完全相等，否则丢弃），"nearest-sample-to-primary" 仅是头文件
注释中预留的契约、未实现；对象级多输入用"≤ 请求时刻的最新样本"（step 语义）。
当前实现的插值对齐覆盖了跨采样率派生；**增量执行**（见下）也已
落地，补齐了 PJ4 chunk 水位推进的效率优势。

**派生增量执行（水位机制，对齐 PJ4 chunk 水位思想）**：

- 注册表 Entry 携带 `waterUs`（基准轴水位，微秒整型）与 `recipe`（配方指纹：
  inputs 对象数组 + interp + degrees + unwrap）。
- **同名重发 `data.derive` = 增量刷新**：指纹一致且未 `force` → 只读
  `[waterUs, tNow]` 新样本窗口（tNow = 各输入表 `lastTimeUs` 最大值，O(1)），
  只算新段，追加缓存；水位推进到新段最大时间戳。指纹变了自动回全量。
- `data.derive.refresh {dataset}`：对该数据集全部 MIMO 派生按配方指纹分组逐组
  增量刷新（同组三条输出，首条推进水位后其余自动 no-op）。返回
  `groups`/`refreshed`（refreshed 只计产出新样本的组）。
- 无新样本 → 幂等 no-op（`noop=true, count=0`），不重复计算。
- 边界纪律：增量窗口内时间比较一律在微秒整型域做（double 秒往返 `llround`
  精确），避免 1ulp 误判；其它输入窗口含 waterUs 时刻样本是合法插值左锚点
  （输出行时间全部 > waterUs，不重复输出）。
- 实时 `appendFrame` 不刷 C++ schema 投影（O(列数)，不能每批调）——增量刷新
  是低频操作，入口处刷一次拿最新 `lastTimeUs`。

---

## 4. 模块（modules）：机制提供者

### 4.1 「是工具不懂业务」的操作化定义

一条硬规则：**模块里不允许出现任何领域词汇**（飞行、姿态、CAN、电池……）。
模块提供**机制 + 插槽**，具体内容由扩展填。

下表是工作台贡献模型之前的模块划分记录。当前数据能力已重建为 `core.data` 等贡献（清单见下方说明），其余模块的落地形态以各自贡献声明为准。

| 模块           | 提供的机制                                                                                      | 声明的插槽                              | 明确不做                       |
| -------------- | ----------------------------------------------------------------------------------------------- | --------------------------------------- | ------------------------------ |
| `mod.data`     | Source 生命周期（打开/关闭/录制/回放）+ 数据集目录（表/列/时间范围查询、订阅变化）+ 驱动 Parser | `source.list` 面板、`dataset.tree` 面板 | 不认识任何格式，不取业务语义   |
| `mod.plot`     | 绘图页：Workbench Contribution，声明 `workbench.editor.plot` customEditor 并注册 provider       | 中央区绘图页签（`*.psplot`）            | 渲染在 fastplot                |
| `mod.analysis` | 分析调度：执行、进度、结果、报告触发                                                            | `analysis.result` 面板                  | 不知道算什么指标               |
| `mod.report`   | 报告导出：声明「报告」页与 `report.export` 入口（PDF 管线在外壳层）                             | `ribbon.page.report` 页                 | 不知道报告内容结构             |
| `mod.script`   | 脚本引擎：Lua 门面、Job 录制回放                                                                | —                                       | 不知道业务语义                 |
| `mod.protocol` | 协议页：Workbench Contribution，声明 `workbench.editor.protocol` customEditor 并注册 provider   | 中央区协议页签（`*.psproto`）           | 不做解码（解码在 ps_protocol） |

> 数据能力已按 VSCode 工作台贡献模型重建为六个贡献（`core.data` / `core.dataset` /
> `core.dataTable` / `core.dataFileViewer` / `core.dataExplorer` / `core.dataLoad`），
> 外加格式发现子贡献 `core.dataLoad.formats`。

### 4.2 模块之间相对独立

- 模块之间**只经意图通信**，互不 include 对方头文件；
- 每个模块声明 `provides` / `requires` 能力名，宿主做拓扑排序；
- 装卸互不牵连：卸掉 `mod.analysis` 不影响 `mod.plot` 继续画图。

### 4.3 新增一个模块不改任何既有代码

模块在自己的 TU 里静态自注册：

```cpp
// 模块 TU 末尾一行：
PS_REGISTER_EXTENSION(SourceModule)   // 需提供 extensionDescription() / create()
```

宿主启动时遍历全局表装载。**宿主、App、其它模块一律不改。**
承载自注册的 target 必须是 **OBJECT 库**（静态库里未被引用的 TU 会被链接器丢弃，
其静态初始化不执行，注册会静默失效）。

## 5. 功能单元：Contribution 与两类 Extension

现行只有三类，不混用：

| 类别                   | 物理位置                               | 登记面                                                                                          | 清单                                                                          | 构建 / 装载                                            |
| ---------------------- | -------------------------------------- | ----------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------- | ------------------------------------------------------ |
| Workbench Contribution | `src/plotscope/workbench/contrib/<包>` | `registerWorkbenchContribution(id, descriptor, phase)`；进程级 `registerWorkbenchContribution2` | 无 `ExtensionDescription` / `activationEvents` / `contributes`                | 随产品目标链接；`initialize()` 自己声明并注册 provider |
| 官方内置 Extension     | `src/plotscope/toolbox/<领域>`         | `registerBuiltinExtension(description, factory)`                                                | `ExtensionDescription` + `contributes` + `activationEvents`                   | 随宿主编译 / 链接，不做动态扫描                        |
| 第三方 Extension       | `src/plugin/<id>`（规划）              | `registerExtension(description, factory)` + 扫描 / 加载                                         | `package.json` 的 `ExtensionDescription` + `contributes` + `activationEvents` | 运行时扫描动态库；数据走 C ABI，UI 走 uischema         |

`src/minimal` 自带的壳功能也按这两类分：`core.workbench.shell` / `core.workbench` 是内置 Extension；`core.settings` / `core.workbench.files` 是普通 Contribution。

### 5.1 Workbench Contribution

Contribution 是随产品目标编译、由工作台按 `LifecyclePhase` 实例化的功能单元：

- 没有扩展清单，也不走 `ExtensionService::bindContributedSurfaces()`。
- 在 `initialize(InstantiationService&)` 里 `declare()` 声明面并注册 provider；`dispose()` 自己撤销。
- id 是稳定身份，重复 id 拒绝登记并返回 false；诊断带 id，不靠 phase 定位。
- `plotscope-minimal` 不链任何 `ps_contrib_*`；`plotscope` 复用同一入口，只在链接面加需要的 contribution。

### 5.2 官方内置 Extension

内置 Extension 随宿主编译 / 链接，用 `ExtensionService::registerBuiltinExtension(description, factory)` 登记：

- `ExtensionDescription` 带 `isBuiltin=true`、`activationEvents`、`contributes`；工厂返回 `IWorkbenchContribution`。
- `ExtensionService` 激活时按 owner 把 `contributes` 挂到对应服务；`initialize()` 不重复挂声明。
- 不做运行时扫描，不 dlopen 自己的包；`core.*` / `app.*` 前缀只给内置扩展。

### 5.3 第三方 Extension

第三方 Extension 用 `registerExtension(description, factory)` 登记，`isBuiltin=false`：

- `--extensions-dir` / `PS_EXTENSIONS_DIR` 下的 `package.json` 由 `ExtensionScanner` 扫描校验。
- `NativeExtensionLoader` 加载动态库并提供工厂；数据走 C ABI，贡献走 `IWorkbenchContribution`，UI 走 uischema。
- 不改壳源码，不使用 `core.*` / `app.*` 扩展 id。

### 5.3a 编辑器与状态栏的声明面

扩展可以声明**自定义编辑器**与**运行层状态栏条目**，与命令/视图同走 contributes 契约：

- **`contributes.customEditors`**：`{viewType, displayName, selector[{mime|filenamePattern}], priority}`。
  字段口径照 VSCode schema——`selector` 是必填（缺失/非数组/全条目非法 → 整条拒载 + 诊断，
  且校验先于 id 占坑，被拒条目不占 `viewType` 名额）；`viewType` 跨 owner 全局唯一，先到者保留。
- **运行层注册**：`CustomTextEditorProvider`（`canOpen/createEditor/save` + 四语义
  `isDirty/setDirtyCallback/saveAs/readonly`）经 `registerEditorProvider(viewType, provider, owner)`
  注册，防冒名——owner ≠ 声明者拒；返回 `IDisposable` 句柄可撤销。
  资源 → 编辑器匹配：selector 命中（mime 精确 / filenamePattern glob 大小写不敏感）、
  provider 在位且回调 `canSupportResource` 为真才算候选；按五档 `EditorPriority`
  的 `priorityToRank` 降序、同档 glob 更长（更具体）者胜，与注册顺序无关，`exclusive`
  命中短路，`explicit` 不进默认裁决（`DEFAULT_EDITOR_ASSOCIATION.id` 本体不参与默认竞争，
  Open With 候选中置顶保留）。默认编辑器 id 为 `default`（`src/minimal/workbench/common/editor.h`
  的 `DEFAULT_EDITOR_ASSOCIATION`，对位 VSCode `workbench/common/editor.ts:39`），
  Scintilla 以 glob `*` + priority `default` 注册做通用文本回退（对位基准
  `editorResolverService.test.ts:1562`），
  不需要扩展即可打开纯文本。无用户关联且可用默认候选多于一个时按 `conflictingDefault`
  弹冲突提示（warning prompt + 存储抑制）。逐项对位见
  [`vscode-alignment.md`](vscode-alignment.md)。
- **`createStatusBarItem(alignment, priority)`**：运行层动态条目（`StatusBarItem` 对位
  vscode.StatusBarItem）——id 自动生成（`dynamic.N`），`show/hide/dispose` 三态，`setText` 显示中
  直推；登记经 `addEntry(entry, id, alignment, priority)`（statusbarPart.ts:59 对位）落同一张
  StatusHub 表。VSCode 无 `contributes.statusbar`（`IExtensionContributions` 无此字段），状态栏项
  一律走此运行时面，manifest 里的 statusbar 由 parser 按未知键拒收。

#### 5.3a' 状态栏生产方（对位 VSCode 1.148.0 的常驻项搬迁）

状态栏服务与 Part 已 1:1 落地，但"空状态栏"缺的是**生产方 contribution**——没有任何内置
组件在启动时 `addEntry`。三套常驻生产方按 VSCode 1.148.0 对位，全部放 `src/minimal`
（两种模式都编，工作台模式也不空），路径/类名/条目 id/command/对齐/priority 逐字对位：

| 源（VSCode 1.148.0）                                             | 本仓文件                                                        | 注册项                                                                                                        |
| ---------------------------------------------------------------- | --------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------- |
| `browser/parts/editor/editorStatus.ts`                           | `workbench/browser/parts/editor/editorStatus.*`                 | RIGHT 六项：`status.editor.selection/indentation/encoding/eol/mode/info`，priority 1005..1000（基准浮点 ×10） |
| `browser/parts/notifications/notificationsStatus.ts`             | `workbench/browser/parts/notifications/notificationsStatus.*`   | `status.notifications`（bell + 未读/进度计数），priority 最右                                                 |
| `workbench/contrib/accessibility/browser/accessibilityStatus.ts` | `workbench/contrib/accessibility/browser/accessibilityStatus.*` | `status.editor.screenReaderMode`（prominent，仅优化模式显示），priority 1006                                  |

数据地基同步补齐：`ITextModel`/`ITextEditorModel` 增 `getEncoding()/getEOL()/tabSize()/
insertSpaces()/getLanguageId()` 契约（默认 UTF-8/LF/4/true/空，带默认实现不破坏既有实现）；
新建 `platform/accessibility` 完整服务栈（`IAccessibilityService` 全套 + `AccessibilityService`
配置驱动四开关 + 三事件），在组合根 `registerSingleton`。这两块是**功能契约**，
不是结构性差异——按"补齐契约不跳过"落地。

结构性差异（非缺契约）：codicon `$(bell)` 在 QLabel 无解析，降级为 Unicode 铃铛；
`Promise<boolean>`/浏览器 `matchMedia` 无对位，改同步 bool + 宿主注入系统偏好。

状态栏条目排布也是结构性差异（非缺契约）：基准 `statusbarItem.ts` 就地更新文本、由 flex 自动重排、
节点不重建；本仓单 `QStatusBar` 只在条目增删时 `reformat`，故 `StatusbarPart::relayout()` 采
「摘除全部条目 → 按 side/priority 重加」触发重算，语义仍是「条目内容变化即重新布局」。重建的两条约束：

- 不可见条目（`updateEntryVisibility` / `contributes.when`）与空文案无图标条目必须显式 `hide()`：
  `QStatusBar::removeWidget` 只对已登记 item 生效并隐藏它，从未登记的部件会停在 `(0,0)` 可见，
  压住相邻条目。
- 重建按 `objectName` 记下并还原条目焦点，避免光标行列等条目刷新时打断状态栏内的键盘导航。

#### 5.3a″ 空组水印：关掉最后一个编辑器后的中央区

对位 `EditorGroupWatermark`（`vs/workbench/browser/parts/editor/editorGroupWatermark.ts`）：
**编辑器组不随内容消失**，关掉组内最后一个编辑器后组变成"空组"，页签条不渲染、中央显示水印
（字标 + 快捷键条目）。补一个「欢迎」占位 tab 既不 1:1，也解决不了关末页签之后布局塌陷的问题
（资源管理器脱离左侧、中央区缩到中间一条）。

三条判定：

1. **空组 = 水印载体 dock。** 水印载体是一条常驻、不可关闭/移动/浮动/钉住的页签
   （`objectName` 前缀 `ps.dock.editor.watermark`，首组为裸前缀、其余组追加序号保证快照键唯一），
   内容控件是 `EditorGroupWatermark`。它同时充当"组的容器"：ADS 的 area 一旦内容空掉就会被
   `removeDockArea` 摘除，而 `addDockArea` 在容器只剩一个 area 时会无条件改写根分割器方向
   （`DockContainerWidget.cpp:1339`），塌陷就是这条链路造成的。空组态下这条页签是 area 里唯一
   页签，且不挂 `titleBarActions`、area 置 `HideSingleWidgetTitleBar` —— ADS 判据"单 dock 且
   `titleBarActions` 为空"于是隐藏整条标题栏，等效基准 `.tabs.hidden`。
   承载差异登记为 `1TO1-EXEMPT:EditorGroupWatermarkDock`。
2. **关闭路径先加后删。** 关最后一个编辑器前先把水印页签插入同一 area，再关编辑器页签；打开
   第一个编辑器时反向：先加真实页签、再摘水印页签。area 全程非空，所以 ADS 既不摘 area、也
   不重建、更不改根分割器方向。三条关闭路径（`closeCurrent` / `closeTabsWhere` / 页签 × 的
   `closeRequested`）统一走这一条：ForceClose 不发 `closeRequested`，故前两条在
   `closeDockWidget()` 之前自己保位。**组状态只在关闭真正发生后切换**（`closed` 分支），保位时
   不预写 `empty`——预写会让"关闭被拦下"的情形留下一个 `empty` 组，而 `removeEmptyGroups`
   会跳过 `empty` 组，那个组从此不会被回收；保位因此带延迟一拍的核对：目标页签仍在 area 上即
   撤销这次保位。
3. **空组承接内容后必须回填 `editorDock()`。** 空组态 `m_editorDock` 为空（水印页签不是编辑器
   页签），首个真实内容接管该页签时要把它填回并把 `objectName` 改回 `ps.dock.editor` /
   `ps.dock.central.tab.N`。否则 `Layout` 里按 `editorDock()` 算比例/归位的依赖全部失明，
   `applyProportions()` 首句就 `return`，"关空后再开内容比例不重算"会留在原地。

水印内容严格按基准：条目集合 = `workspaceEntries`（Show All Commands；Open Chat 经 owner 裁定
暂缓）→ 不足 `MINIMUM_ENTRIES = 3` 时从 `otherEntries`（Go to File / Find in Files / Start
Debugging / Toggle Terminal / Open Settings）过滤后 **shuffle 补位**；过滤三重判据 = 命令已注册
（`CommandsRegistry::hasHandler`，不得用展示元数据判存，否则出死按钮）→ 有键位绑定 → 上下文
（本仓候选均无 `when`）。条目不点没有效果，所以每个条目必须真实可执行。字标是两套资源
（`letterpress-light/dark.svg` 随 `ColorScheme`），高对比两套归入 `theme.h` 已登记的"无高对比
色表"裁剪。`workbench.tips.enabled`（对位 `editorGroupWatermark.ts:133` 的 `SETTINGS_KEY`）关闭时
只清空快捷键条目、字标保留——基准 `render()` 早退只 `clearNode(this.shortcuts)`，不碰
`.letterpress`。图标与字标都随主题重新烘焙，故 `themeChanged` 与键位保存后都要重灌一次水印。

### 5.3b 设置 = 内置 Settings editor 与中央区判定

**设置是一种编辑器**（照 VSCode，不是"设置页"）：

- **viewType 核源码定死** `workbench.editor.settings2`（VSCode `SettingsEditor2.ID`；
  以 VSCode 源码为准）。owner `core.settings`。**设置页走 EditorPane 注册面**：
  `SettingsEditor2` 实现 `IEditorPane`，经 `EditorPaneRegistry::registerEditorPane` 注册，
  不再出现在 `CustomTextEditorProvider`（`registerEditorProvider`）表；`editorService.openEditor`
  先查 EditorPane 面再回退 customEditor 面（对位基准把 EditorPane 与 customEditor 分开，
  md 预览等仍走 customEditor，两套契约并存各自迁移另立项）。这是工作台内对设置页的
  唯一身份特判点（按 viewType 命中 EditorPane 面），其余编辑器无 id 特判。
- **独立输入类** `SettingsEditor2Input`（`services/preferences/common/preferencesEditorInput.h`，对位基准
  `preferencesEditorInput.ts:21-64`）：`SettingsEditor2Input : EditorInput`，typeId
  `workbench.input.settings2`、合成资源 `vscode-settings:settingseditor`、name `Settings`，
  构造时经注入的 IConfigurationService 建立**真实** `Settings2EditorModel`（对位基准
  `@IPreferencesService` → createSettings2EditorModel）：该 model 订阅 `onDidChangeConfiguration`
  标脏并发 `onDidChangeGroups`，`settingsGroups()` 脏缓存从配置服务读回声明分组、`setAdditionalGroups`
  追加外部分组、`dispose` 退订。`resolve()` 返回真 model；`IEditorService.openEditor(input)` typed 路径经
  `EditorPaneDescriptor::instantiate(parent, ref, input)` 把 input 传下，`SettingsEditor2::createEditor(input)`
  从 `input.resolve()` 取 model 注入 `SettingsEditorWidget`——视图从 `model.settingsGroups()` 读分组、
  订阅 `model.onDidChangeGroups` 重建，`input → model → view` 链完整接通（对位基准 setInput → model）。
  `EditorPaneRegistry::getEditorPane(input)` 按输入 typeId 反查 pane（对位基准按 input 类反查），
  `registerEditorPane` 第二参为输入 typeId。不再用裸 `IResourceEditorInput` + viewType 直开设置页。
- **配置外部变更监听**：`SettingsEditorWidget` 构造时订阅 `onDidChangeConfiguration`
  （`changed` + 配置服务 reload 广播的全量变更），`settings.json` 由 `TextFileEditor`
  保存监听器识别 basename 后触发 `reloadConfiguration()`，设置页随变更 `refresh()`——
  不再只有主动 `refresh()` 一条路径（对位基准配置服务变更事件驱动设置页刷新）。
- **`contributes.configuration`**：`IConfigurationNode` + 扁平点号键 `IConfigurationPropertySchema`（归位 `platform/configuration/common/configurationRegistry.h`）
  （字段白名单 + `category`）；禁 `tab/section/horizontal` 布局节点（排版归工作台）；
  属性键进共用 `seenIds`、**整条校验通过后再占坑**（被拒不占、后到递补）。
- **`IConfigurationService`**（`workbench/common`，对位
  vs/platform/configuration 的同名服务）：minimal 只带 `core.settings` 的「通用」组，
  实现 `src/minimal/workbench/contrib/settings/browser/ConfigurationService`，
  持久化直接走壳的 `ConfigurationService`；完整产品若接业务声明，由 contributions
  提供 `IConfigurationNode`，不再走 assembly 中间层。
- **Settings editor 归 minimal 壳**（`src/minimal/workbench/contrib/settings`）；
  **中央区只认 editor**：新入口一律 `IEditorService::openEditor`；
  内置命令 `workbench.action.openSettings` 的执行体即打开 settings 编辑器页签
  （`workbench.*` 保留前缀归工作台 handler，扩展 handler 让出）；页签必须能回答
  自己的 `IResourceEditorInput`。`viewsContainers.area` 白名单
  `sidebar/bottom/auxiliary/ribbon`——`area:"central"` 拒载 + 诊断，恒不存在。

### 5.3c contributes 契约：登记挂载、反激活撤销

**Extension 的 `contributes` 只有一条挂载路径**：`ExtensionService::registerExtension()` 在扩展登记时调用
`bindContributedSurfaces()`，按 owner 把 manifest 声明挂到对应服务；`activate` 只负责创建
`IWorkbenchContribution` 和注册运行层 provider，不重复挂声明；`deactivateExtension()` 先
`dispose()` 运行层，再按 owner 无条件撤全部声明。扩展反激活后再次激活时，若声明面已不在，
重新执行同一条 binder。外部扩展禁止使用 `core.*` / `app.*` 扩展 id（保留给工作台内置），
`ExtensionService::registerBuiltinExtension()` 是内置专用入口。

Workbench Contribution 没有 `contributes` manifest，不走这条 binder：声明面与 provider 都在
`initialize()` 里自己完成，`dispose()` 自己撤销。

内置功能分两类，不混用：

- **声明型内置扩展**：`core.workbench.shell`（Ribbon 页/组/动作）与 `core.workbench`（panel
  Output/Problems 容器与视图）走 `ExtensionService`；`initialize()` 为空，只借 binder 挂 manifest。
- **行为型内置 contribution**：`core.settings` 与 `core.workbench.files` 走
  `registerWorkbenchContribution(id, descriptor, phase)`；`initialize()` 自己 `declare()` 声明面
  并注册 provider/命令，`dispose()` 自己撤销，不依赖 `core.settings` 扩展。内置 id 先于外部扩展
  占位，外部同名 view/owner 会在 `ViewRegistry::declare()` 的全局冲突检查处被拒。

`registerWorkbenchContribution` 的 id 是稳定身份，重复 id 拒绝登记并返回 false；诊断带 id，
不再只靠 phase 定位。

| `contributes` 字段                                        | 登记时挂载                                                                | 运行时消费                                                                                                                                                         | 反激活撤销                                                                      |
| --------------------------------------------------------- | ------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------- |
| `commands` / `commandPalette`                             | `CommandService::addCommandMetadata()`                                    | 命令面板、菜单按 metadata 读 title/category/icon/when                                                                                                              | `removeCommandMetadata(owner)`                                                  |
| `viewsContainers` / `views`                               | `ViewRegistry::declare(doc, owner)`；跨 owner 的容器/view id 冲突整份拒绝 | 扩展 `initialize` 注册 `registerViewProvider()`；`ViewsService::openView`/读回按 `views.when` 求值；已开 ViewPane 由 `closeViewsOfOwner(owner)` 撤 dock 与侧栏登记 | `ViewRegistry::undeclare(owner)`（声明 + provider）+ 已开视图关闭               |
| `customEditors`                                           | 同上；`viewType` 跨 owner 唯一                                            | `registerEditorProvider()`，owner 必须等于声明者；`editorViewTypeFor()` 按 selector/priority 选                                                                    | 同上                                                                            |
| `configuration`                                           | `ConfigurationService::declare(owner, specs)`                             | Settings editor 读 `configurations()`；扁平点号键                                                                                                                  | `undeclare(owner)`                                                              |
| `menuItems`                                               | `MenuRegistry::appendMenuItem(place, item)`                               | Titlebar/ViewPane 按 place 读；`label/icon` 非空时覆盖 command title/icon，`when` 由命令层求值                                                                     | `removeMenuItemsByOwner(owner)` + `removeMenuMetadata(owner)`，发 `menuChanged` |
| `statuses`                                                | `StatusbarService::registerSpec(spec)`                                    | `StatusbarPart` 建条目并读 `text()`；`when` 在条目创建/上下文刷新时求值                                                                                            | `unregisterSpecsByProvider(owner)`，发 `statusSpecRemoved`                      |
| `themeTokens`                                             | `ThemeService::registerExtensionTokens(owner, tokens)`                    | `IThemeService::color()` 的 fallback 表                                                                                                                            | `unregisterExtensionTokens(owner)`                                              |
| `colors`                                                  | `ThemeService::registerExtensionColors(owner, colors)`                    | `IThemeService::color()` 的 dark/light 表                                                                                                                          | `unregisterExtensionColors(owner)`                                              |
| `ribbonPages` / `ribbonGroups` / `actions` / `activities` | 壳扩展 `core.workbench.shell` 的 `contributes`                            | `Workbench::rebuildRibbon()` / ActivityBar 装配                                                                                                                    | 随工作台壳生命周期，不按第三方扩展卸载                                          |

口径补充：

- `contributes.configuration` 是 VSCode 的单数键；`IExtensionContributions.configurations` 是仓内聚合后的复数成员。
- `themeTokens` 是单值兜底 token；`colors` 是 dark/light 双值。`ThemeService::color()` 的顺序是
  内置主题表 → `themeTokens` → `colors`，内置色永远优先。
- `menuItems.label/icon` 非空时由 Titlebar/ViewPane 直接使用，空则回退 command 的 title/icon；
  `views.when` 在 `ViewsService::openView`/`viewsInContainer` 消费点求值，`statuses.when` 在
  `StatusbarPart` 建条目和上下文刷新时求值；空 `when` 恒真。
- `deactivateExtension(owner)` 保留登记以便再次 `activateExtension`；`unregisterExtension(owner)`
  才从登记表删除并允许同一 id 重新登记。反激活时已打开的 ViewPane 由
  `IViewsService::closeViewsOfOwner(owner)` 撤 dock，再撤声明。
- 不做 JS extension host / Node RPC；外部扩展按原生动态库 + package.json 登记，仍走本表。

### 5.3d minimal 内置 File Explorer 与推荐编辑器

`core.workbench.files` 是标准内置 workbench contribution，不是扩展：由
`BuiltinExtensions.cpp` 的 `registerStandardBuiltinExtensions()` 登记，随 minimal 组合根
装配。它声明 Activity Bar `workbench.view.explorer`、Sidebar 容器
`workbench.explorer`、视图 `workbench.explorer.fileView`；声明面只留 views，不再声明
文本编辑器（文件由默认编辑器 `default` 唯一承载）。声明面与
provider 都在 `FileExplorerContribution::initialize()` 自包含，入口不 include 具体 contrib
头、不写工厂、不写 viewId。

标准内置（shell/builtinViews/Settings/files）集中在 `BuiltinExtensions.cpp`；产品入口只给
`ProductConfiguration`，defaultPanels 由入口按产品身份写入；新增内置功能只改对应清单。

`src/plotscope/workbench/contrib/scripting` 不是内置扩展，是普通 workbench contribution：在自己的 TU 里用
`registerWorkbenchContribution2("core.scripting", ...)` 做进程级登记，`initialize()` 里声明
`script.lua` customEditor 并注册 `CustomTextEditorProvider`。`plotscope-minimal` 不链它；`plotscope`
产品目标复用同一份 `gui_main.cpp`，只在链接面多链 `ps_contrib_scripting`。入口不 include
scripting 头、不写工厂，minimal 源码里不出现 scripting/Lua 分支。

- 工作区根来自 `ProductConfiguration::workspaceFolder`；minimal 入口按 VSCode 的位置参数
  语义把 `plotscope-minimal <folder>` 写进去，缺省当前目录。
- File Explorer 用 `QFileSystemModel` + `QTreeView`；双击文件时用 `QMimeDatabase` 构造
  `IResourceEditorInput`，先走 `EditorService::editorViewTypeFor()`，空结果兜底到默认编辑器
  `DEFAULT_EDITOR_ASSOCIATION.id`（`default`，`fileActions.contribution.cpp` 的打开路径），
  无匹配写 `file-explorer` 诊断消息，不静默失败。
- `editorViewTypeFor()` 只接受 selector 命中、provider 在位且 `canOpen(ref)` 为真的候选；
  否则 Settings 的 `application/json` selector 会抢走普通 JSON 文件。
- 文本编辑器可编辑、修改即脏、Ctrl+S 保存同一文件；文件不可读或超过 5 MiB 时
  页面切只读并显示原因，正常文本不做只读特例。
- 文件操作语义（对位 1.148.0 `fileCommands.ts` / `fileActions.ts`）：paste 按 cut→移动
  （同盘 rename、失败回退复制+删除）/复制→递归复制，目标名冲突走 `explorer.incrementalNaming`，
  粘贴进自身子树被拒（`moveIntoSelf` 防护）；删除分 `moveFileToTrash`（回收站，不可用降级前
  二次确认，不静默真删）与 `deleteFile`（Shift+Delete 永久删除）两个 handler；
  `copyRelativeFilePath` 相对工作区树根。diff 编辑器未落地，`compareFiles` /
  `compareSelected` 的命令与菜单项不注册（gap 已挂账），`selectForCompare` 只维护
  context key、无用户可见承诺。
- 文件树载体：`QFileSystemModel` + identity 代理 + 视图层过滤。自研 `ExplorerModel` 过滤层
  被否决（长期技术债过高）；`QSortFilterProxyModel` 叠加 `QFileSystemModel` 动态填充在
  Qt 6.8.3 有持久索引越界崩溃（探针实证）。因此 `sortOrder` 家族与 `compactFolders` 摘除并
  登记 gap——`QFileSystemModel` 无排序谓词通道、单子目录压缩需模型/视图双端配合，载体可
  交付时回接。
- FOLDERS 标题条 4 按钮（view/title menu）：`createFileFromExplorer` /
  `createFolderFromExplorer` 按 `registerCommandAlias` 语义别名转发、`refreshFilesExplorer`
  重建对象图并按旧展开集恢复、`collapseExplorerFolders`；图标 codicon
  new-file/new-folder/refresh/collapse-all，order 10–40，后两条 `f1:true` 进命令面板。
- 文件树键位表由纯函数 `explorerCommandForKey` 承载（11 条键位逐字对位
  `fileActions.contribution.ts:55-142`，when 由 `ExplorerKeyState` 在视图分发器求值）；
  explorer 命令进 F1 命令面板（newFile/newFolder/copyFilePath/copyRelativeFilePath +
  标题条两条 f1）；dotfile 由模型层 `QDir::Hidden` 放行、隐藏职责全部落在视图层
  `files.exclude` 的 `setRowHidden`；目录图标 codicon folder/folder-opened 两态随展开态
  （默认 Seti 主题 `hasFolderIcons=false` 的事实口径）。
- 树空态用 `QStackedLayout` 切 EmptyView（"No Folder Opened" + New File/Folder 按钮）；
  OPEN EDITORS 子视图以 EditorPart 组模型为数据源（EditorPart 晚装配时懒补订），dirty 徽章
  走 input `onDidChangeDirty` 链路，关闭复用 `closeActiveEditor` 命令通道。
- `explorer.*` / `files.exclude` schema 经 ConfigSpecs declare 逐字注册；`autoRevealExclude`
  （reveal 前排除裁决，true=排除 / false=反排除）与 `openEditors.minVisible`（列表预分配
  槽位）按基准实现。
- 交互面：多选 `ExtendedSelection` + `explorerResourceMultiSelection` 上下文键；拖拽接管走
  drop 目标纯函数 `findValidDropTarget` 裁决 + 自包含防护（裁决物在 `explorerDropTarget.h`，
  对位 `fileCommands.ts` 的 `findValidPasteFileTarget`），不让模型静默移动；rename / newFile /
  newFolder 用 `setIndexWidget` 行内编辑（`QPersistentModelIndex` 抗行重排，Enter/Escape/滚动
  三路退出）；工作台级右键菜单按 group 边界渲染分隔线（`contextView.separator`）；twistie 用
  chevron、缩进参考线双色 hover。

### 5.4 状态表全景：一张表说清谁是什么

**架构裁决：通用容器零自研，业务只写领域语义，模块之间不互相认识**
（不设 `OrderedTable` / `StaticTable` / `EntryBase` 这类"机制库"抽象）：

- 需要键值存储，一律用 Qt 容器 `QMap<Key, T>` / `QList<T>`——标准、够用、无自研维护成本。
- 值条目是纯 struct，不继承任何虚基类；身份是字段，不是虚函数。
- 不设"门牌 + 全局注册树"（`RegistryNode` / `RegistryTree`）：活对象不进全局树，跨模块读
  数据走 `IDataEngineService` 契约 + `ServicesAccessor` 注入，模块之间不通过全局树互相认识。

| 层                     | 表                                                     | 容器本体                                    | 工作台保留的领域语义                                                 |
| ---------------------- | ------------------------------------------------------ | ------------------------------------------- | -------------------------------------------------------------------- |
| **进程级静态表**       | `ParserService`                                        | 函数内 static `QMap<QString,ParserEntry>`   | C ABI 解析器资产（进程一份）；插件句柄单独 `QMap` 同 id 存放         |
|                        | `RecordingBackendRegistry` / `RecordingFormatRegistry` | 函数内 static `QList` + register/unregister | 录制后端/格式自注册，空 id 与无效条目拒收；**归 `ps_recording`**     |
| **工作台声明**         | `ViewRegistry`                                         | `QHash<viewId, 工厂 + owner>`               | 视图/编辑器 provider 表（`registerViewProvider`；owner 整批撤）      |
|                        | `ExtensionRegistry` / `MenuRegistry`                   | contributes 声明 / 菜单项登记               | 扩展声明集中登记；工作台按声明摆放 Ribbon 页/组/动作与菜单           |
|                        | `TransformRegistry`                                    | `QMap<QString,TransformDescriptor>`         | 实例归 Workbench 持有；`all()` 按 QMap 键序                          |
| **运行态**（会话实例） | `DatasetRegistry`                                      | `QObject` + `QMap<DatasetId,Dataset>`       | id 分配、datasetAdded/Removed 信号；由 `IDataEngineService` 独占持有 |
|                        | `SourceRegistry`                                       | `QObject` + `QMap<int,DataSourceInfo>`      | id 分配、信号、解析器绑定关系、dataset 反查                          |
|                        | `DerivedSeriesStore`                                   | `QObject` + `QMap<QString,Entry>`           | 同名覆盖刷新缓存、水位推进、按 dataset 级联清理                      |

**选型纪律**：

- **键值存储用 `QMap`，序列用 `QList`**：不引入自研容器层；`find` 用 iterator，
  `remove` 用返回 count 判断是否命中。值条目是普通 struct，无虚基类。
- **业务表是纯 `QObject` + 自有 `QMap`**，由 `IDataEngineService` 独占持有并经契约显式传递；
  无生命周期的进程级能力表用函数内 static `QList` + register/unregister/find/ids。
- 模块之间不互相认识：跨模块读数据走服务契约，不 include 别的实现头、不挂全局树、
  不继承进程级门面（`AppContext` 的形态已被否决）。

**贡献体系纪律（无虚基类、无包装类、无 kind 字符串索引）**：

- 五类贡献 = 五个纯数据 struct（`UiAction` / `ScriptSpec` /
  `DataAsset` / `DocEntry` / `ExampleEntry`，见 `Contribution.h`），身份
  （id / provider / domain）是字段，不是虚函数；provider/domain 由 mount()
  自动写入，包作者永远不填。
- 包 = 一份纯数据清单（`Pack`：六个列表 + 解析器所有权）。包作者填清单 →
  `toolbox.mount(std::move(pack))` 挂进去；`unmount(packId)` 按 provider 原子撤。
- 查询 = 按类型读表：`toolbox.uiActions.find(id)` / `panels.values()`，类型即
  身份，无转型、无 `(kind,domain)` 二维索引（领域过滤就是对条目 domain 字段过滤）。
- 解析器是唯一有行为的贡献（真有 parse），走注册表内的解析器通道，与数据表并列。
- **自注册纪律**：进程级能力表用函数内 static `QList` + `register/unregister/find/ids`
  （录制格式/后端即此形态），不依赖跨 TU 静态对象初始化顺序；不手写全局裸容器。
  `ParserService` 的 C ABI 表已迁到函数内 static `QMap`，插件句柄单独 `QMap` 存放。
- **libs 静态对象纪律**：libs 是库——只提供机制与类型，真实对象的实例化必须严谨：
  实例归组合根持有，构造期注入（`TransformRegistry` 由 `Workbench` 实例化、
  `DatasetService` 由 `DataWorkbenchContribution` 持有）。
  libs 里允许的静态真实对象仅限一种形态：**进程一份、无生命周期、自注册表**
  （`ParserService` 的 C ABI 表、录制格式/后端表），必须挂 `[静态纪律·合法]` 注释；
  有运行时生命周期的状态禁止放静态存储，一律由服务持有。
  **词汇表纪律**：`Repository` 一词已消灭——会话实例容器一律 `XxxRegistry`，
  内部委托泛型表；看到类名即知"运行态实例"还是"进程级能力"。

> 不设 `SinkRegistry` / `data.sink.*`（流录制会话）：自造契约一律不要。录制能力由
> `RecordingFormatRegistry` / `RecordingBackendRegistry`（`ps_recording`）承担，录制路走
> `data.record.*` + `Recorders`，不另起 Sink 概念。

## 6. GUI：外壳 + 功能视图（两层）

**不自研 ribbon / docking**——SARibbon（MIT）与 Qt-ADS（LGPL-2.1）已在仓库内 vendored，
不联网、不引新依赖。ADS 以共享库方式链接。

外壳**不设** `DockManager` / `RibbonManager` 这类中转类：
第三方组件已提供对应能力，再包一层同名类只是转发。
外工作台只保留**一个绑定器**：

```text
registry::ExtensionRegistry / ViewRegistry / MenuRegistry（纯数据：Ribbon 页/组、视图/容器、菜单项声明；面板/编辑器走 ViewRegistry 的 provider + 声明里的 area）
        ↓
gui::Layout 与各 Part（唯一知道 SARibbon / ADS 的地方）
   ribbon.page  → SARibbonCategory
   ribbon.group → SARibbonPanel
   action       → QAction → SARibbonToolButton
   Region::PrimarySidebar / SecondarySidebar / Panel → ads::CDockWidget
   Region::Editor                                      → 中央页签
```

插槽是**纯数据**（在 core，无 QWidget），所以：

- headless 也能查询"某领域贡献了哪些入口"（CLI 可用）；
- 业务 UI 随扩展装卸，app 骨架不动；
- 第三方组件可整体替换，只改绑定器。

### 槽容器：工作台声明工作台的，模块声明模块的

注册表只承载 **RibbonPage / RibbonGroup** 两类有真实消费者的容器；逻辑区域
（`ActivityBar / PrimarySidebar / SecondarySidebar / Panel / Editor`）是工作台的代码常量
（`registry::Region` 枚举），**不进** slot 注册表。

- **工作台级容器**：文件 / 视图两页（外加暂留工作台的开始聚合页）及其分组，声明在 host 层
  `host::shellContributes()`——一处声明，随 contributes 数据面 mount，headless 与 GUI 同一份。
- **业务容器**：数据 / 绘图 / 脚本 / 协议 / 分析 / 报告等页与分组，由各模块在
  override `contributes()` 经声明式数据贡献 Ribbon 页/组（宿主统一灌回）；
  工作台不预置业务页。

历史教训（仍成立）：`contributes().ribbonPages/ribbonGroups` 幂等（先到者为准），若同一容器在 host 与 GUI
两处声明，信息更全的那份会被静默丢弃。因此工作台级容器只在 `ShellContributions` 一处；
模块容器只在该模块 `onAttach` 一处。`test_architecture` 死槽检查钉死：注册表内
kind 仅限 RibbonPage/RibbonGroup，旧 Dock/Canvas/Menu 槽与方位名槽归零。

### 6.1 按功能分组，不产生上帝类

需求原文：「不要把所有的 ui 功能全部塞到 mainwindow.cpp，导致以后无法管理，
生成了一个上帝类 …… 按照功能模块拆分，一个功能组织在一起。」

**架构判断**：GUI 分两层，**外壳层不认识任何功能视图**：

```text
gui/
  shell/                    外壳层：只做装配，零业务
    MainWindow               窗口骨架：建 ribbon、dock，装模块、存取状态
    Layout / 各 Part          唯一知道 SARibbon / ADS 的地方
    ViewsService / EditorService / StatusbarService
                             工作台服务器实现（声明读回 + 创建摆放 + 状态推送），
                             工作台内注册进服务容器；模块按名取用，没有 UI 上下文门面

  views/                    通用绘图能力（将来抽成独立绘图库，类似 Qwt）
    plot/                    绘图画布 + 通道视图 —— 是**可独立复用的绘图库**，
                             不属于任何模块/领域；bench/shot 等工具也直接用它
```

**plot 的演进方向**：绘图会被抽取成一个类似 Qwt 的独立库（`modules/plot/gui/` 是它的
前身），所以它**不属于任何模块、不聚合进 `modules/`**——它是能力库，模块
（`PlotModule`）只是通过 `openView`/`openEditor`（views/editor 声明）使用它。
这也决定了它必须留在 `gui/views/`（或未来的 `libs/plot/`），而非功能目录。

#### 统一定则：物理位置与逻辑位置正交

**这是每个 module 都必须遵守的定则，不是 data 的特例：**

> **物理位置为开发管理，逻辑位置靠 CMake 表达，两者正交。**
>
> - **物理位置**（文件放哪个目录）只服务于**开发时便于查找、编辑、管理**：
>   一个功能的模块、专属 UI、action、意图聚合在一起，作为完整单元。
> - **逻辑位置**（这段代码属于 headless 还是 GUI、进哪个 target）**一律由 CMake 表达**，
>   与文件放在哪个目录无关。
> - 两者**正交**：不因逻辑归类去搬目录，也不因物理聚合去模糊逻辑边界。

据此，一个功能（模块 + 它的 UI + action + 意图）**物理上放在一个目录**，
数据能力落在 `src/plotscope/workbench/contrib/dataload/`，按工作台贡献拆成多个进程级贡献，各自用
`registerWorkbenchContribution2` 登记、`IDisposable` 精确撤销：

```text
src/plotscope/workbench/contrib/dataload/
  DataWorkbenchContribution.cpp          core.data        数据中枢、命令、Ribbon、状态栏
  DataTableEditorContribution   core.dataTable   workbench.editor.dataTable customEditor
  DatasetTextModelContribution  core.dataset     dataset:/file:/stream:/serial: 四个 scheme 的文本模型内容来源
  DataFileViewerContribution.cpp core.dataFileViewer workbench.editor.dataFileViewer customEditor（只读查看器）
  DataImportContribution.cpp      core.dataLoad    data.load 摄取链、来源画廊、加载进度
  FormatDiscoveryContribution.cpp core.dataLoad.formats 格式声明索引装配（contributes.datatypes → DatatypesRegistry）
  DataExplorerContribution.cpp  core.dataExplorer 命令层：数据命令 handler + 贡献装配（原 3347 行巨型文件拆出）
  DataExplorerTree.cpp          （视图层）       数据源树 widget + viewsContainers/views 声明
  DataExplorerShared.h          （内部头）       命令 id / 树节点角色 / 薄辅助的单一真相源
  common/                       机制库（ps_context 等；ps_dataset 在 plotscope/dataengine/common/model、ps_parser_core 在 plotscope/dataengine/common/parser）
```

数据模型归 contrib 所有，不进 `ps_minimal` 的 serviceCollection——装卸数据贡献不牵连最小闭包。

判据（一个 view 归哪）：

| view 的性质                                        | 归属                                                    | 例子                                                    |
| -------------------------------------------------- | ------------------------------------------------------- | ------------------------------------------------------- |
| 只服务一个功能的专属 UI                            | **聚合进该功能目录**，`<功能> + <功能>_gui` 两个 target | `plot-canvas` → `plotscope/workbench/contrib/plotting/` |
| **通用能力库**（可独立复用，将来抽成 Qwt-like 库） | **留 `gui/views/`**（未来 `libs/plot/`），不进任何模块  | `plot-canvas` —— 绘图是能力库，不是模块 UI              |
| 形态随领域变（扩展提供）                           | **留 `plotscope/toolbox/<域>/gui/`**，永不进 modules    | `car.can-browser`                                       |

注意区分"跨功能"与"通用能力库"：`plot-canvas` 留 `gui/views/` 的根本原因是
**它是要独立成库的绘图能力**，而非单纯因为被 bench/shot 多处使用——后者只是
"可独立复用"的表现。领域面板则相反：它**永远属于领域知识**，放 `plotscope/toolbox/<域>/gui/`，
既不进 `modules/`（模块是机制，不懂业务），也不进 `gui/views/`（会污染通用层成领域杂物箱）。

> **绘图内核已落地为 `libs/fastplot/`**（原"将来抽 Qwt-like 库"兑现）：纯 Qt Widgets、
> 不依赖 core，含视口/刻度/轴/包络曲线/缩放平移读数/六仪表/频谱柱状等部件。
> `modules/plot/gui/AxesView` 退化为**宿主**：只做取数（Rust LOD）+ 把 LOD 喂给 fastplot，
> **集成边界**：fastplot 库不认识主题/数据，
> 颜色由宿主在 `applyPalette()` 里从 palette 注入，曲线色在 `pushToPlot` 时按当时主题取——
> 库保持纯净，定制在宿主侧做。集成测试：`fastplot_*` 四套 + `ps_test_plot_io`。

关键：**物理聚合不改逻辑解耦**——模块仍只发字符串 id（`openView`），
不 include 视图头；视图经 views/editor 声明 + provider 装配（同 TU 同次完成）。
CMake 保证 CLI 只链 headless 那一半：`ldd` 验证 CLI 与 headless 测试
都无 `libQt6Widgets`，也不含 `DataManagerPanel.cpp.o`。

两条铁律：

1. **外壳不 include 任何 views/ 下的头文件**。MainWindow 从 201 行降到 117 行，
   且对视图类的引用数为 **0**。
2. **视图之间靠数据中枢的共享状态协作，不是互相引用**：

```text
数据集树双击 ──▶ data.table.open 命令 ──▶ openEditor(dataset:/<id>/<table>)
                            │
                            ▼
                  表格编辑器从 DatasetService 的注册表取数据集/表
                            │
                            ▼
                  DataTableModel 按页懒加载 kernel typed 列 ──▶ 表格
```

数据集树**不认识**表格编辑器，只按 id/表名打开资源；编辑器**不认识**树，
只从数据中枢按资源取数。两者都订阅注册表的 `datasetAdded` / `datasetRemoved`
随数据增删刷新。加第三个视图时只要订阅同一组信号、按资源打开，
**谁都不用改**。若改成视图间直接调用，就成了网状结构，加一个视图要改多个文件。

### 6.2 视图层声明 + provider 装配

每个视图在自己所属呈现层的装配 TU 里声明并注册（同 TU 同次完成）：先 `declareView`
再 `registerViewProvider`，写法见 `DataExplorerContribution::initialize()`。
模块只发 viewId 字符串（`ui.openView("<viewId>")`），不依赖 Qt Widgets——CLI 保持纯 Core。

**工程要点**：各呈现层必须是 **OBJECT 库**。静态库中未被引用的目标文件会被
链接器丢弃、静态初始化不执行，装配会**静默失效**（声明/provider 缺席、功能消失
且无任何报错）。契约测试显式断言声明与 provider 都已登记，守住这条不变量。

### 6.3 领域自带面板：形态随业务变

模块需要某个面板，但**面板的形态本身就是领域知识**时怎么办？
（CAN 报文浏览器长什么样取决于 DBC 信号；波形调参面板取决于参数表；
地图轨迹面板取决于地图数据。）

结论是：**形态归扩展**，而不是塞给 `gui/views/`（那会让通用视图层长成领域杂物箱），
也不是让模块给出（模块是机制，不懂业务）。

分工是本机制的核心：

| 层                  | 载体                                     | 内容                                         | 谁可见                                        |
| ------------------- | ---------------------------------------- | -------------------------------------------- | --------------------------------------------- |
| **声明**（纯数据）  | `contributes.viewsContainers/views` 声明 | id / 标题 / 容器 area / 图标                 | 工作台经 IViewsService 读回（启动期校验可见） |
| **机制**（纯数据）  | `IViewsService` / `IEditorService`       | `QHash<viewId, 声明+工厂>`；QWidget 前置声明 | registry/workbench，谁都能调                  |
| **实现**（QWidget） | 扩展的**呈现层**                         | 真正的面板类，`installXxxViewFactories` 装配 | 仅 GUI                                        |

描述与实现用**同一个 id** 关联。扩展因此拆成两个产物：

```text
plotscope/toolbox/<域>/                  知识层：协议 + 描述（纯数据，CLI 也链接）
plotscope/toolbox/<域>/gui/              呈现层：QWidget 面板（只 GUI 链接）
                                  依赖方向：呈现层 → core，不依赖 ps_workbench_browser
```

**模块侧的用法**（它不知道面板是领域还是通用、由谁提供）：

```cpp
// 按 id 打开；实现来自同一组 views 声明，通用/领域视图同一入口
QWidget *p = ui.openView("automotive.canBrowser");
```

标题/图标来自 views 声明——领域面板的形态（含标题）由扩展决定，
而不是被 `SecondarySidebar` 的"属性"覆盖掉。

**两条工程不变量**（都在契约测试里钉死）：

1. **呈现层必须是 OBJECT 库**：装配 TU 的注册靠链接参与，STATIC 库会丢弃未引用目标文件。
2. **每个需要领域面板的可执行文件都必须显式链接呈现层**——包括 GUI 测试。
   漏链的后果是 `CanBrowserPanel.cpp.o` 不进测试二进制、装配不发生，表现为"views 声明在、
   provider 缺席"。
   headless 测试则**故意不链**，借此守住 CLI 不含 `libQt6Widgets`。

`test_gui` 的闭环：扩展经 contributes.views 声明 → provider 装配生效 → 模块
按 id openView 打开到面板 → 标题/形态由扩展决定。启动期校验确保
引用面与声明面对账。

### 6.4 主题子系统：token 化配色，深浅双主题

主题是**横向 GUI 基础设施**（深浅两套主题必须同时成立）。
`ThemeService` 设计为一条单向链：

```text
语义 token  →  双主题色表（唯一色值来源）  →  QSS + palette  →  各控件
     ↑                    ↑
  视图只认 token      ThemeService 认领 theme.* 意图
```

**组成部分**（纯 token 色表在 `libs/uischema`，状态/QSS/图标渲染在 `gui/theme/`）：

| 部件                                        | 职责                                                                                                                                                | 关键约束                                                                                                                |
| ------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------- |
| `uischema::ThemeTokens`                     | 双主题色表、纯取色函数、系列分类色与可读性适配（无状态、无 Widgets，只依赖 QtGui 值类型）                                                           | 十六进制色值**只在色表出现一次**                                                                                        |
| `ThemeService`（gui）                       | 当前主题状态与持久化、扩展包兜底色、QSS/palette 生成、认领 `workbench.action.selectTheme` / `toggleLightDarkThemes`；静态取色入口委托 `ThemeTokens` | 视图一律 `color(token)` / `styleSheet()`                                                                                |
| `Layout::applyDockTheme` / `RibbonPart` QSS | 把 token QSS 套到 SARibbon / ADS                                                                                                                    | 绑定器是唯一知道 SARibbon 的地方；不碰 ThemeService 具体类型                                                            |
| `AxesView`（fastplot 画布宿主）             | `changeEvent(PaletteChange)` 里调 `applyPalette()`，从 `palette()` 取色重设 fastplot 的画布/轴/标题                                                 | fastplot 库内不认识主题、颜色在构造时定死；宿主侧用 palette 覆盖，库保持纯净；曲线色在 `pushToPlot` 时按当时 palette 取 |

**四条设计判据**：

1. **三通道一起换肤，缺一不可**。只设 QSS 会漏掉自绘画布与 SARibbon 内部控件；
   必须 `Fusion style + 全局 palette + 全局 QSS` 三管齐下，再给 SARibbon 单独设
   token QSS（它自绘、全局 QSS 压不住）。实测反例：只设 QSS 时画布与 ribbon 保持浅色。
2. **主题走意图，且是系统级**。`workbench.action.selectTheme` / `toggleLightDarkThemes` 由 GUI 装配期创建的
   ThemeService 以 `@system/theme` 注册（不经模块初始化期）；按钮只声明 `commandId`，点击/脚本/回放
   同一条路径。headless 无此 handler，收到主题命令诚实报"无处理器"——主题是纯展示态，
   不该在无界面的 CLI 里造假实现。
3. **生命周期归工作台**。ThemeService 的 QObject parent 是 `MainWindow`（工作台内装配），与系统级
   handler 同生共死；`themeChanged` 信号驱动 ribbon 换肤，主题状态写入 `app/theme`（SettingsStore，
   跨工作区）。
4. **烘焙成位图的图标必须重建，不能只换 QSS**。Qt 没有 `currentColor`，`renderThemeIcon()`
   在动作注册那一刻就把 `foreground` 烧进 `QIcon` 位图（Qt 侧已批准的着色特例，VSCode 无此问题）。
   因此 `themeChanged` 里除了 `applyTheme`（QSS + palette）还要 `ribbon->refresh()` 重建动作，
   否则运行时切主题后图标仍是旧主题色（压在浅底上几乎不可见）。`refresh()` 重建 category 时保持
   用户当前 ribbon 页不变（按页 id 恢复，该页不存在时才落第 0 页）；命令执行触发的重建同理。
   同理，图库这类走
   `CE_ItemViewItem` 的代理绘制，只有 `::item` 子控件的前景色能压到条目上，视图级 `color`
   无效；底色交给 palette `Base`，QSS 里不要再写 `background`（会把 palette 覆盖回去）。

`test_gui` 钉死：双主题同 token 不同色、契约 token 齐全、未知 token 显洋红告警、曲线色
随主题、`mapStyleSheet` 替换、意图切换改状态并发信号、全局 QSS/palette 落地。

### 6.5 数据源面板：源卡片 + 字段/参数/消息三视图

信息层与交互形态见 `docs/screenshots/PlotScope-Source-Inspector.png`，
数据全部走仓库抽象：

```text
标题：数据源 · N 已连接
上段：源卡片        DataSourceRepository（状态点 / 名称 / N 通道 / 元信息 tooltip）
   ↓ 选中
中段：字段 N | 参数 N | 消息 N  ← 三 chip（计数来自真实元数据）
      [ 搜索字段 / 参数 / 消息 ]
下段：检查器（QStackedWidget）
      字段树   数据集 → 表 → 列（列可拖到画布 / 双击激活）
      参数表   参数 / 值（ULog params/facts 文本键值表）
      消息表   消息 / 速率 / 字段 / 首时刻（事件 / 话题时序表）
```

**为什么是三视图**：字段是数值通道（画图用），参数是键值配置，
消息是事件/话题流，三者的数据形态和消费者都不同，不能压成单一树。

| 设计点       | 做法                                           | 原因                           |
| ------------ | ---------------------------------------------- | ------------------------------ |
| 面板数据来源 | 订阅源/数据集注册表信号                        | 面板只读元数据，不持有业务状态 |
| 数据源访问   | 只用 `DataSourceRepository` / `DataRepository` | 不引入面板私有数据类型         |

**只读展示骨架的边界**：参数/消息 tab 展示真实的**表清单 / 列结构 / 行数 / 首时刻**，
`params`/`facts` 的 name→value 文本键值也已显示真实值——走 `Dataset::textAt` /
`readTextRows` → Rust FFI `ps_dataset_text_at`（`PS_VALUE_TEXT` 列随机读，NUL 结尾写入
调用方缓冲），`data.params` 命令回传真实键值项。数据源卡片的文件加载完成态显示"已加载"而非"已停止"——加载完成是
文件的自然终态，不是人为停止。

**未实装**（无底层支撑，不造空按钮）：设备调试。协议检查不内嵌在本面板——
它是独立对话框（`modules/protocol/gui/ProtocolInspectorDialog`，消费 IMessageParser），
领域级形态归 `plotscope/toolbox/<域>/gui/` 的领域面板机制。派生通道已在
字段树右键菜单实装（走 `data.derive` 只读预览）。

**源右键菜单**只放有底层支撑的动作，全部走命令通道：`data.reload` / `data.export` /
`data.clearCache`；"设为活动源"是状态切换，直接改活动源服务。

#### 判据一：源 id 与数据集 id 是两套空间，不可混用

一个源可扇出多个解析器、产出多个数据集，故 `activeSourceId`（源）与
`activeDatasetId`（数据集）必须分开。曾把 datasetId 写进 `activeSourceId`，
于是 `data.reload` 按源 id 查源表必然落空——**表现为"重载"按钮永远报
"没有可重载的数据源"**，而单元测试因显式传了源 id 一直是绿的，缺陷只在视图路径上。

现在：`DataSourceRepository::sourceOfDataset(datasetId)` 提供反查，
`setActiveChannel` 只改活动数据集、不动活动源。
`test_gui` 用**真实加载路径**（`data.load` 意图）覆盖这条链——
直接往仓库塞数据集是测不到源归属的。

#### 判据二：显示名与定位路径分开存

`DataSourceInfo.name` 是**显示名**（文件名），`origin` 是完整路径。
早前把完整路径塞进 `name`，列表里就是一长串被列宽截断的路径。

#### 判据三：卡片/chip 用 palette 关键字取色，深浅主题自动适配

源卡片与三 chip 的样式用 Qt QSS 的 `palette(button)` / `palette(highlight)` /
`palette(alternate-base)` 等关键字取色，深浅两套主题自动跟随、不写死十六进制色值。状态语义由卡片文字如实呈现（运行中/已加载/错误…）。
`ThemeService::activeTheme()` / `themeColor()` 静态入口仍供其它需要按 token 动态取色的
视图使用。

#### 判据四：拖拽画图——画布只解码，取数仍走命令通道

绘图走 `ps_contrib_plot` + `PlotEditorWidget` 的 VSCode customEditor 契约，字段拖放由
`ChannelMime` 落到 `PlotEditorWidget` 的 `DataProvider`。判据本身有三条：拖拽与双击同源、
单一数据变更源、内存铁律。

字段树的"列"节点可拖到画布（`ChannelMime` 线协议：`datasetId|table|column` 逻辑标识，
不传裸指针）。两端职责严格切开：

- **数据树**只 `encode`，**画布**只 `decode`——两者唯一共享的是无依赖小头 `ChannelMime.h`
  （`libs/dataset`），互不 include（星形解耦，不是网状）。
- `AxesView::dropEvent` 解码合法 MIME 后**只发 `channelDropped` 信号**，不认识意图层；
  `ChannelView` 订阅后调 `setActiveChannel` → `activeChannelChanged` → `showChannel`
  → `plot.channel` 意图取数。**与双击同一条单一路径**，所以拖拽/双击/脚本三条入口
  行为必然一致，且可录制回放。
- 之所以用"更新活动通道"而非直接 `showChannel`：避免 `setActiveChannel` 发出的
  `activeChannelChanged` 再触发一次渲染（同一拖拽画两遍）。单一数据变更源，
  多个订阅者各自响应——这是进程级状态共享的意义。
- 非法 MIME（非通道格式）被拒、不改画布状态；`dropChannel()` 把"解码+派发"与
  Qt 的 QDrag 投递机制解耦，headless 测试可直接验证这条链（真实拖拽由 QDrag 投递同一函数）。

### 6.6 plotting 会话层

绘制内核与会话层分离：内核 `libs/fastplot` 负责曲线与栅格化，会话层 `ps_contrib_plot` 的
`PlotEditorWidget`（customEditor）负责画布宿主、页面管理、LOD 取数与交互框架。三条不变量：

- **内存铁律**：每条曲线 `(x,min,max)` 三元组数 ≤ 画布像素宽，与数据行数无关；缩放/平移后按
  可见时间窗与像素宽重新取数。
- **双 Y 轴由用户选择**：每条曲线有 `rightAxis`，右键菜单（view action `plot.series.axis`）可
  勾选；左右轴分别用 `setYRange` / `setYRange2` 定界，不混算（混算会让右轴曲线被左轴量级
  压扁）；挂轴分配随视图状态序列化。
- **字段追加同源**：双击与拖拽走同一追加路径，按 `datasetId|table|column` 去重；颜色由
  palette 黄金角色相偏移分配，全局 Y 范围取可见曲线的 min/max。

视图动作集：`plot.series.clear` / `plot.series.list` / `plot.series.axis` / `plot.setType` /
`plot.instrument.setKind`，配合 `plot.export.png` / `plot.export.csv` /
`plot.state.save|restore` / `plot.legend.toggle`。页面/拆分/最大化、AB 测量、书签/时标、播放头
是增量需求，不阻塞主线。

### 6.7 协议编辑：纯逻辑库 + SPI 解析器 + 薄编辑器

- `libs/protocol`（`ps_protocol`，只依赖 `Qt6::Core`）：段解析 / 表达式 /
  变体 / 校验 / 过滤算法，产出端为中立的 `ProtocolDecodeResult`（channels + 统计），
  宿主再决定是否落 Dataset。
- SPI v2 解析器 `CustomProtocolParser`（`plotscope/toolbox/common`）：`configure` 收
  `{ "template": "<psproto JSON>" }`，feed 缓冲字节、finish 一次解码，经
  `PsParserSink::frame_batch` 吐出 `PsFrameBatch`。解析器自身**不读文件**。
- 配置边界：`templatePath` 是配置路径，由 `IFormatDriver::prepareParserOptions()`
  读文件展开为 `template` 文本注入解析器；`DataLoadHandler` 调用该钩子，但
  Workspace 申请单仍记录原始 `templatePath`，保证可重放。
- 新增通用 `ImportDialog` 的 `file` 字段类型（QLineEdit + 浏览按钮），供协议模板选择。
- 协议页 `workbench.editor.protocol`：以 customEditor 接入中央区页签，新建 / 打开 /
  保存 / 校验 / 试算单帧，逻辑全部委托 `ps_protocol`，不复制任何解码规则；不经意图注册。
- `PropertySchema`（`libs/uischema`）属性契约：schema 由提供者声明、属性表只是视图，
  先定契约避免 plotting 属性页与协议编辑器长出两份私有属性面板。

### 6.8 图库与快捷键

- **gallery 是纯数据声明**：`UiAction` 加 `galleryGroup`（组名）与 `icon`（缩略图 id，
  值域 `plot/<kind>`，呈现侧归并后单一字段）等字符串字段，headless 可读、core 不碰
  QWidget。缩略图 QIcon 由模块呈现层装配时注册进 `IconRegistry`，工作台只按 id 查表。`RibbonPart` 按组把动作收进一个
  `SARibbonGallery`（单行模式 + IconOnly + 分组）。某个包卸载，图库项随动作一起消失。
- **plot 类型 gallery**（`ribbon.group.home.plottype`）：12 种图型缩略图
  与"常用/曲线/地图3D/仪表"分组。缩略图绘制在 `application/gui/theme/PlotThumbnails`，
  颜色走 `ThemeService`（token 名 `panel`；未知 token 返回洋红 `#FF00FF`，误用即缩略图发紫）。
  点击走 `plot.setType`：曲线/散点在 AxesView 内切（`Curve::setScatter`）；
  仪表/地图/3D 切到 `plot.instrument` 视图（`plot.instrument.setKind`）。
  数据绑定（把当前通道喂进仪表）属后续增量，gallery 切换本身已可用。
- **parse 类型 gallery**（`ribbon.group.home.sources`）：由格式驱动动态生成图库项（CSV/ULOG/自定义协议…），点选按该驱动后缀弹文件对话框，
  仍走 `data.load` 意图——与通用导入、CLI/脚本同一加载路径。
- **快捷键是动作属性**：`UiAction.shortcut`（如 `Ctrl+O`），`RibbonPart` 建 QAction 时
  `setShortcut`。快捷键 → 同一 action id → 同一意图，GUI/脚本/快捷键语义一致；
  快捷键不散写 `QShortcut`——动作换控件承载不失效。默认值：`file.open=Ctrl+O`、主题切换 `Ctrl+T`。
- 契约测试钉死：12 图型分 4 组、格式驱动进来源库、打开数据 `Ctrl+O`、双轴 round-trip、
  图型切换路由——全部 headless 可读，不依赖起 GUI。

### 6.9 UI 顺序契约：order 显式化

UI 排布顺序不依赖绑定/装载先后，全部由 order 字段显式表达：

- **`UiSlot.order`**：`slotsOfKind(RibbonPage)` 按 (order,label) 排 → 9 页顺序固定；
  `childrenOf(page)` 按 group.order 排 → 同页面板左右顺序固定。
- **`UiAction.order`**：`actionsIn(area)` 按 (order,id) 稳定排 → 组内按钮顺序、gallery 分类
  出现顺序都固定。`RibbonPart` 按 `actionsIn` 返回顺序聚合 `galleryOrder`，于是图库分类
  顺序也随 order 可控（gallery 用十位=分类、个位=组内序的全局编号）。
- 意义：顺序与装载/注册顺序彻底解耦；headless 可断言（test_gui 钉死页顺序、
  绘图页 7 组顺序、分组归属、组内升序、gallery 分类顺序），GUI 表现即可复现。
- 不靠 `QList::append` 先后决定顺序——否则插件加载顺序一变，按钮位置就跳；
  order 字段使顺序稳定且不写死在外壳。

### 6.10 可见性 when 与三层作用域

动作/面板/视图标题项的可见条件用 `when` 串表达，挂在对应贡献数据上。registry 只存
字符串，求值统一归 `libs/command`（`ContextKeyExpr` / `ContextKeyService`），外壳装配时调
命令层求值器，机制层不反向依赖命令库。

- 白名单语法：`!`、`&&`、`||`、括号；`==` `!=` `<` `<=` `>` `>=`；`in` / `not in`；
  `=~` / `not =~`。未定义键求值为假，解析失败折成恒假。
- 三层作用域 `Shell / Panel / View`：求值从最内层 View 往外查，先命中者胜；**同名键
  内层覆盖外层**（View 盖 Panel、Panel 盖 Shell），清空内层逐级回退。
- 同一 `when` 串启动期只解析一次，重复求值走编译缓存；上下文变化只重算结论。
- 键名空间按域划分，模块只能写自己域内声明的键。细则见下文「when 可见条件」。

### 6.11 下拉型动作：宿主与子项

一组动作要收成一个带下拉的按钮时，靠两个呈现字段表达，命令与 actionId 不变：

- **`submenuHost`**：`RibbonMenuItem` 的呈现字段，写宿主动作的 actionId。同组内声明同一
  宿主的动作按 order 聚合，宿主自己仍是组内普通按钮；组尾为每个宿主挂一个 `QMenu`，
  按钮设 `MenuButtonPopup`——主区点击走默认动作，箭头弹出菜单。
- **`submenuLabel`**：宿主在下拉首项的文案，空表示与按钮同名。按钮文案与下拉首项因此可以
  分开写：SARibbon 大按钮宽度有限（约 60px），宿主动作标题只能取短名，下拉里才写全称。
- **不新增动作身份**：下拉项都是原动作的同一个 actionId，声明了 `submenuLabel` 时菜单首项
  用同图标代理项，`triggered` 转发到宿主动作。一个命令不出现两个 id，GUI/快捷键/脚本同路。

例：文件页「截图」组，按钮「截图」，下拉首项「整个窗口」（`file.screenshot`）、次项
「当前画布」（`plot.screenshot`）。宿主标题写全称会在大按钮上截断成「整个窗…」，文案分离
不必改按钮宽度。

### 6.12 壳视觉常量

minimal 壳的视觉尺寸集中在这里，避免各部件各写一套：

- Activity Bar 与设置按钮图标 24px；条目浅底、右侧 1px `Mid` 分隔线，选中项左侧 2px
  `palette(highlight)` 条。
- 侧栏默认宽度 240px，可拖拽范围 170–360px；`Layout` 的初始区域尺寸、内容
  `maximumWidth` 与 `SidebarPart::setWidth()` 共用同一上限，历史配置超限时夹到 360。
- 文件页“设置”沿用齿轮，`help.about` 使用独立 `info.svg`。
- 区域显隐（`Ctrl+B` / `Ctrl+J` / `Ctrl+Alt+B`）由 `Workbench::setPartHidden` 下发状态栏
  反馈：只有显隐确实发生后才报“已显示/已隐藏”；辅助栏位置没有视图容器（空壳）时
  不执行显隐，提示“辅助栏没有视图可显示”。

## 7. 视图层：可插拔，而非模式枚举

12 种绘图模式（TimeSeries/Xy/Scatter/Bar/Histogram/Spectrum/Horizon/Compass/Gauge/Traj3D/GpsMap/Surface3D）
各自独立成类。做法：

- **plot 模块**提供 View 宿主机制：画布、页面管理、LOD 取数、交互框架
  （缩放/平移/框选/游标/图例/书签/联动光标）；
- **扩展**提供具体 View 类型：每种一个独立类，注册到视图注册表；
- 加新视图 = 新增一个类 + 注册，**不改任何既有视图、不改 plot 模块**。

12 种模式的实现参考既有绘制与交互逻辑，
但按新边界拆成独立类。

## 8. 单元划分与依赖

现行单元划分（完整物理映射、依赖矩阵与判定顺序）：

| 单元   | 内容                                                           | 关键 target                                                                                                        |
| ------ | -------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------ |
| 地基   | 无状态基础契约                                                 | `ps_foundation`                                                                                                    |
| 机制库 | 可复用的机制能力                                               | `ps_base_browser` · `ps_instantiation` · `ps_commands` · `ps_theme` · `ps_configuration` · `ps_log` · `ps_product` |
| 契约层 | 工作台契约与服务                                               | `ps_workbench_common` · `ps_views` · `ps_contributions` · `ps_actions` · `ps_statusbar` · `ps_debug`               |
| 业务包 | Workbench Contribution / 官方内置 Extension / 第三方 Extension | `ps_contrib_*`；`toolbox` 与 `plugin` 按各自契约                                                                   |
| 外壳   | 工作台外壳与内置贡献                                           | `ps_workbench_browser` · `ps_workbench_theme`                                                                      |
| 入口   | 进程组合根                                                     | `plotscope-minimal` · `plotscope` · `plotscope-minimal-cli`                                                        |

依赖严格向下：入口 → 外壳 → 业务包 → 契约层 → 机制库 → 地基。业务包只允许向上链 `ps_minimal` 这一个 API 门面，不链 `ps_workbench_browser` / `ps_workbench_theme`；业务包之间不互相 include、不互相链接。

- `src/minimal` 是可独立发布、可复用于其他应用的通用工作台；不认识 PlotScope 业务，不 include 业务头文件，宿主不引入 Node / Electron。
- `plotscope-minimal` 闭包只含 minimal 与外壳库，零 `ps_contrib_*`。
- `plotscope` 复用同一份 `gui_main.cpp`，只在链接面加 `ps_contrib_scripting`。
- 产品身份只来自 `ProductConfiguration`；壳内无产品常量、无产品分支。

守卫分两处：`tools/ci/architecture-visibility.toml` 定 `minimal/**` 不引业务代码、业务区不引外壳实现，以及业务包的登记 token；`cmake/WorkbenchLinkGuard.cmake` 定工作台直接链接面零业务、产物闭包零业务、业务包不直链外壳实现。链接判据用 target 名，其余用源路径，两边不互相抄。规则只加严，不为绕过加豁免。

### 8.1 机制资产清单

写代码前先查本清单；清单里没有的机制，先登记、在对应库实现并配契约测试，再开始用。禁止在业务代码里临时自造注册表或状态容器。

| 机制                                                      | 能力                                           | 纪律                                              |
| --------------------------------------------------------- | ---------------------------------------------- | ------------------------------------------------- |
| `ps_foundation`                                           | `Result<T>`、事件、公共常量                    | 统一错误返回与跨层通知；不自造错误码体系          |
| `ps_base_browser`                                         | ActionBar / CompositeBar / Grid / IconRegistry | 通用控件，零业务                                  |
| `ps_instantiation`                                        | 服务注册与作用域                               | 只用 `ServiceIdentifier<T>`，不提供字符串 locator |
| `ps_commands`                                             | 命令表、键位、`when` 求值                      | 命令 id 稳定；`when` 只走 `ContextKeyExpr`        |
| `ps_theme` / `ps_configuration` / `ps_log` / `ps_product` | 主题 token、配置、日志、产品 spec              | 产品身份只在 `ProductConfiguration`               |
| `ps_workbench_common` / `ps_views` / `ps_contributions`   | 工作台契约、视图注册、Contribution 生命周期    | 扩展只链 `ps_minimal` 公开面                      |
| `ps_statusbar` / `ps_actions`                             | 状态栏与工作台动作                             | 壳内实现，不给业务直接持有                        |
| `ps_workbench_browser` / `ps_workbench_theme`             | Parts、Layout、Workbench、主题渲染             | 不链任何 `ps_contrib_*`；ADS/SARibbon 保持现状    |

## 9. 命令与贡献分发

所有前端入口走同一条命令表：GUI 点击、CLI 命令、脚本调用经
`CommandsRegistry.registerCommand(id, handler)` 注册，`ICommandService.executeCommand`
统一分发。命令 handler 是 C++ 可调用对象，按 id 取最近注册的一条执行；
菜单项 `MenuRegistry.appendMenuItem` 以 command id 挂到 Ribbon/命令面板，
二者都返回 `IDisposable`，由持有方在 dispose 时精确撤销。

命令元数据（title/category/icon/shortcut）在 C++ 侧随命令注册一并登记
（SARibbon 承载豁免，已登记）；本仓无 package.json，
不把声明拆成独立扩展点文档。工作区状态变化经 Qt 信号（`datasetAdded` /
`datasetRemoved` 等）广播，视图订阅信号自行刷新，不经全局意图执行器。

### data.\* 宿主级命令：只搬有底层支撑的能力

数据加载与派生操作（`data.load` / `data.dataset.*` / `data.table.open`）是宿主级
命令，由 `DataWorkbenchContribution` 在工作台 `BlockStartup` 阶段注册：

| 命令                                | 归属                | 底层支撑                                         |
| ----------------------------------- | ------------------- | ------------------------------------------------ |
| `data.load`                         | `core.dataLoad`     | `IngestOrchestrator` 按格式嗅探 + 扇出解析器落库 |
| `data.load.pick`                    | `core.dataLoad`     | `QFileDialog` 选路径后转 `data.load`             |
| `data.dataset.add/clear/list/count` | `core.data`         | `DatasetService` 进程级 `DatasetRegistry`        |
| `data.table.open`                   | `core.dataExplorer` | 按 `dataset:/<id>/<table>` 打开 customEditor     |

铁律：**只实现底层有 API 支撑的能力，不造点了没反应的空按钮。**
录制/回放依赖已不存在的前端门面，按铁律不提供服务。

### 9.x 绘图贡献（ps_contrib_plot）能力落点与契约豁免

`src/plotscope/workbench/contrib/plotting` 的绘图页以 customEditor + Workbench Contribution 1:1 接入，不经过任何
模块级门面；绘图能力按"能按契约承载的都按契约"落到下列位置：

| 能力                                                                                | 落点                                                                                                                              | 状态                           |
| ----------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- | ------------------------------ |
| 12 种图表渲染（折线/XY/散点/姿态/罗盘/仪表/频谱/柱状/直方图/3D 轨迹/GPS 轨迹/瀑布） | `fastplot` 内置组件 + `Figure::setPrimaryView` 按 `viewType` 分派                                                                 | ✓ 已搬                         |
| A/B 测量、书签、平移、滚轮缩放、十字光标                                            | `fastplot::Zoomer/Panner/Picker` + `Axes::setAB/setBookmarks`                                                                     | ✓ 已搬                         |
| 左右/上下拆分、网格选择、页面增删、视图撤销                                         | widget 命令 + 迁入的 `GridPickPopup`/`ViewState`                                                                                  | ✓ 已搬                         |
| 播放/暂停/循环/速率/步进 + 时间条                                                   | 迁入的 `PlaybackEngine`/`TimelineWidget`（纯 Widgets）                                                                            | ✓ 已搬                         |
| 状态栏游标读数、语义色 token                                                        | 状态栏走 `IStatusbarService::addEntry`；游标/A-B 由 contrib 直接 `registerColor` 注册 `charts.*` token，网格走官方 `charts.lines` | ✓ 已搬                         |
| 通道数据绑定                                                                        | `PlotEditorWidget::DataProvider` 注入点：宿主按 `datasetOrigin`+`table.column` 提供通道                                           | ✓ 契约内接入点（不依赖老门面） |
| 工作区快照撤销                                                                      | widget 内 `QJsonObject` 快照栈（上限 64 步）                                                                                      | ✓ 已搬                         |
| 属性面板                                                                            | 需 selection 服务 + 命令通道，minimal 无该契约服务，暂由 Ribbon 命令承载                                                          | ⛔ 契约豁免                    |

**绘图语义色 token（已按契约接入，非豁免）**：`PlotEditorContribution` 构造期直接调用
`platform/theme` 的公开函数 `registerColor` 注册 `charts.cursor`/`charts.abMeasure`
两个深浅双值 token，`dispose()` 用 `deregisterColor` 按 id 精确撤销。这与 VSCode 内置工作台贡献
（`workbench/contrib/debug/browser/debugColors.ts`、`testing/browser/theme.ts`、`chat/common/widget/chatColors.ts`
等）在代码里直接 `registerColor` 的做法 1:1 对齐——`contributes.colors` 是给第三方扩展的通道，
不是唯一通道。名字用 `charts.*` 前缀对齐官方色卡命名空间，这两个 id 官方色卡没有，是本贡献补的。
**网格线色不自创 token**：直接用 VSCode 官方 `charts.lines`（半透明前景，比 `charts.foreground`
曲线淡一档），既 1:1 对齐又避免网格与数据直线撞色；网格线一律取 `charts.lines`，不另设
`plot.grid` 这类自造 token。`PlotEditorWidget` 经 `pushSemanticColors()` 把
游标/A-B 实色推给 fastplot overlay、把 `charts.lines` 设成各轴 `gridInk`，主题切换时重推。
`registerColor` 不含 `registerExtension` 子串，不撞架构守卫；与扩展加载路径
`registerExtensionTokens` 是两套机制，勿混。

**契约豁免（不是能力缺失，是当前 VSCode 契约无干净落点，不强搬）**：

1. **属性面板**：属性面板若照搬，需要全局 selection 服务 + 命令通道的强绑定。VSCode 基准并无全局
   `ISelectionService`——"选中什么"分散在
   编辑器控件选区、各 view 自己的 model 与 context key（`listSelection`/`activeEditor`）里；
   属性面板按契约应做成监听自身 model 的 view contribution，由 editor 提供选中图元状态，
   而非订阅一个全局 selection 服务。minimal 没有该服务不是漏移植，图型/曲线属性编辑暂由
   Ribbon 命令承载。

## 10. 明确不做

- 不自研 ribbon / docking（用 SARibbon / ADS）；
- 不用 C++ 虚函数做扩展边界（跨不了 dll）；
- 不让解析器直接写存储（它只做转换）；
- 不在 core 引入 QWidget（headless 纯净）；
- 模块里不出现领域词汇（机制与知识严格分离）；
- 不做数据库后端（当前不需要，数据层为此预留）。

## 11. 目录归属与单元契约

本节是 `src/` 各目录定位与依赖的**人类可读权威**。新增代码先在这里判归属，再动手；与任何文档冲突时以本节为准。**机器可执行的真源**分两处：目录可见性与业务登记面在 `tools/ci/architecture-visibility.toml`，链接面在 `cmake/WorkbenchLinkGuard.cmake`。守卫与本节不一致时，改守卫，不为绕开守卫而改判据。

VSCode 参考基线固定为 `microsoft/vscode` tag `1.148.0`（commit `661626d0e72f97806550790a98fb87116c9db825`，2026-11-25）。宿主是 Qt/C++，不引入 Node / Electron；ADS 承载 docking、SARibbon 承载顶部 ribbon，保持现有实现，不按 VSCode 的 grid/titlebar 替换。`src/minimal` 是可独立发布、可复用于其他应用的通用工作台，不认识 PlotScope 业务，也不 include 任何业务头文件。

### 两棵树的定位（先判树，再判层）

`src/` 顶层是两棵平级树，判归属先问「属于骨架还是业务」，再问「在哪一层」：

- `src/minimal/`：对位 VSCode `vs/` 的通用工作台骨架，可独立发布、可复用于其他应用（目录改名待定，命名空间随改名一并脱产品名）。它不认识任何业务类型。
- `src/plotscope/`：`minimal` 的业务面，内部按与 VSCode 同构的层序排：

  | 层            | 认识什么                   | 内容                                                                                                                                                                               |
  | ------------- | -------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
  | `base/`       | 值                         | `Result`、错误码表；零依赖，只许骨架 `base/common`                                                                                                                                 |
  | `platform/`   | 进程与磁盘，不认识数据格式 | 运行时桥（句柄/事件/线程）、落盘与缓存、字节获取与目录监听。**当前是空层**，见 `src/plotscope/platform/README.md`                                                                  |
  | `dataengine/` | 数据格式与数据             | 相当于 VSCode `vs/editor/`：数据引擎（`common/{model,parser,uischema,transform,protocol,format,services}` + `contrib` + `ingest` + `recording` + `services`），headless 可独立链接 |
  | `workbench/`  | 用户                       | 工作台装配：`common/`（参数表渲染件）+ `contrib/<包>`（dataload / plotting / protocol / scripting / report / mcp / examples）                                                      |
  | `toolbox/`    | 官方格式知识               | 内置扩展（common / autopilot / automotive / robotics / gnss），与 `workbench` 平级，随产品编、走扩展描述面                                                                         |

- 判据用一句话：**换掉数据集，这段代码还能原样复用吗？** 能且不碰磁盘 → `base`；能但要碰进程/磁盘 → `platform`；不能 → `dataengine`；只在用户面前成立 → `workbench`。

方向是单向的：`workbench → dataengine → platform → base → minimal/{base,platform}`，反向为 0（守卫 `@minimal forbid @plotscope`）；plotscope 树只随全量模式编，工作台模式（`PS_WORKBENCH_ONLY=ON`）下它整棵不存在，骨架因此可单独交付。

### 物理布局（权威映射，新增代码先对表）

**归哪个单元看 target，不看物理目录**：`minimal/base/` 下同时有地基与机制库；`plotscope/workbench/contrib/<包>/common/` 里放的是机制库，包本体才是业务包。目录只决定"代码放在哪个包里"，归属由 target 名与依赖决定。

| 物理目录                                                                                     |  单元  | target                                                                                                                                                                              | 内容                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          |
| -------------------------------------------------------------------------------------------- | :----: | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `src/minimal/base/common/`                                                                   |  地基  | `ps_foundation`                                                                                                                                                                     | 事件 / 公共常量，无状态 INTERFACE（Result 不在此，已落 plotscope 底座 `plotscope/base/common/result.h`）                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| `src/minimal/base/parts/storage/`                                                            |  地基  | `ps_storage_base`                                                                                                                                                                   | 存储骨架（对位 `base/parts/storage`）：`IStorageDatabase` / `IStorage` / `Storage` / `MigratingStorage` / `SQLiteStorageDatabase`；只依赖 Qt Core/Sql 与 `ps_foundation`，不含服务语义                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| `src/minimal/base/browser/`                                                                  | 机制库 | `ps_base_browser`                                                                                                                                                                   | 通用控件库 `base/browser/ui`（actionbar / compositebar / grid / iconRegistry），可给第三方复用，零业务                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| `src/minimal/platform/instantiation/`                                                        | 机制库 | `ps_instantiation`                                                                                                                                                                  | 服务实例化注册（VSCode `platform/instantiation` 对位）                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| `src/minimal/platform/commands/`                                                             | 机制库 | `ps_commands`                                                                                                                                                                       | 命令注册表、键位绑定、`when` 表达式求值                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       |
| `src/minimal/platform/theme/`                                                                | 机制库 | `ps_theme`                                                                                                                                                                          | 主题 token 与取色契约                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| `src/minimal/platform/configuration/`                                                        | 机制库 | `ps_configuration`                                                                                                                                                                  | 配置服务（扁平 `scope/key`，无 default 层）                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| `src/minimal/platform/log/`                                                                  | 机制库 | `ps_log`                                                                                                                                                                            | 日志通道                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| `src/minimal/platform/product/common/`                                                       | 机制库 | `ps_product`                                                                                                                                                                        | 产品 spec（`ProductConfiguration`），窗口标题/关于页等身份来源                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                |
| `src/minimal/platform/{workspace,environment,notification,dialogs,telemetry}/`               | 契约层 | `ps_workspace` · `ps_environment` · `ps_notification` · `ps_dialogs` · `ps_telemetry`                                                                                               | platform 服务实现（默认 headless 实现，UI 由上层注入）                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| `src/minimal/workbench/common/`                                                              | 契约层 | `ps_workbench_common` · `ps_views` · `ps_actions` · `ps_contributions`                                                                                                              | 工作台契约：access 接口 + `vscode.*` 服务接口 + `IWorkbenchContribution`                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| `src/minimal/workbench/contrib/debug/common/`                                                | 契约层 | `ps_debug`                                                                                                                                                                          | 调试契约（对位 VSCode `debug/common`）：State / Breakpoint / DebugModel / IDebugService；断点状态唯一源，scripting 业务包经 `ps_minimal` 公开面、`ps_editor_scintilla` 直接消费                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| `src/minimal/workbench/common/`                                                              | 契约层 | 同上                                                                                                                                                                                | 工作台契约与接口（无 `include/` 容器，已平铺）                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                |
| `src/minimal/workbench/common/contributions/`                                                | 契约层 | `ps_contributions`                                                                                                                                                                  | `Contribution` / `IWorkbenchContribution` / `LifecyclePhase` / `WorkbenchContributionsRegistry` / `parseManifestContributes`（声明层归位 `services/extensions/common/extensionContributions.h`）                                                                                                                                                                                                                                                                                                                                                                                                                              |
| `src/minimal/workbench/browser/actions/`                                                     | 契约层 | `ps_workbench_actions`                                                                                                                                                              | 工作台动作注册面                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                              |
| `src/minimal/workbench/services/statusbar/browser/`                                          | 契约层 | `ps_statusbar`                                                                                                                                                                      | 状态栏服务                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    |
| `src/minimal/workbench/services/{extensions,editor,themes}/`                                 | 契约层 | 编入 `ps_workbench_browser` / `ps_workbench_theme`                                                                                                                                  | 扩展服务（`ExtensionService` / `ExtensionScanner` / `NativeExtensionLoader` / `ExtensionDescription` / `ps_native_abi.h`）、编辑器服务、主题服务                                                                                                                                                                                                                                                                                                                                                                                                                                                                              |
| `src/minimal/editor/common/languages/supports/`                                              | 契约层 | 编入 `ps_workbench_browser`                                                                                                                                                         | 语言支持：`tokenization`（token 类型 → 主题键映射）、`syntaxHighlighter`（`QSyntaxHighlighter` 规则表）                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       |
| `src/minimal/workbench/browser/`                                                             |  外壳  | `ps_workbench_browser` · `ps_workbench_theme`                                                                                                                                       | 外壳：Parts（titlebar / activitybar / sidebar / panel / editor / statusbar / views）、Layout、`Workbench`                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                     |
| `src/minimal/workbench/contrib/{files,settings,output,quickaccess,keybindings,diagnostics}/` |  外壳  | 编入 `ps_workbench_browser`                                                                                                                                                         | 内置贡献（VSCode `workbench/contrib/*` 对位），随外壳库编译、不单独成 target                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| `src/minimal/code/electron-main/`                                                            |  入口  | `plotscope-minimal` · `plotscope`                                                                                                                                                   | GUI 入口 `main.cpp`（对位 `vs/code/electron-main/main.ts`）；`plotscope` 复用同一入口，额外链 scripting / protocol / plot / dataload / mcp 五个 contribution 与内置编辑器 `ps_editor_scintilla`（`plotscope-cli` 同样复用入口，链 scripting / protocol / plot / dataload）                                                                                                                                                                                                                                                                                                                                                    |
| `src/minimal/code/node/`                                                                     |  入口  | `plotscope-minimal-cli`                                                                                                                                                             | headless CLI 入口与参数解析                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                   |
| `src/plotscope/base/common/`                                                                 |  地基  | `ps_plotscope_base`（INTERFACE）                                                                                                                                                    | plotscope 树最底层：产品公共类型 `result.h`（`Result`/`ResultVoid`）。对位不了 VSCode 的物品放这里，minimal 骨架不存在同名件；纯头，include 根仍为 `src/`                                                                                                                                                                                                                                                                                                                                                                                                                                                                     |
| `src/plotscope/platform/`                                                                    | 契约层 | —（空层，未接构建）                                                                                                                                                                 | 数据侧基础服务契约的落位：外部运行时桥（句柄/事件/线程）、落盘与缓存位置、字节获取与目录监听。判据「认识进程与磁盘，不认识数据格式」，现在一条契约都还没抽出来，故不建空 target，等抽 `IRuntimeService` 时一次立起来（见 `src/plotscope/platform/README.md`）                                                                                                                                                                                                                                                                                                                                                                 |
| `src/plotscope/dataengine/common/{uischema,transform,parser,model,protocol,format}/`         | 机制库 | `ps_uischema` · `ps_parser_core` · `ps_parser` · `ps_dataset` · `ps_protocol` · `ps_dataformat`                                                                                     | 数据引擎：参数表 metadata（`ParamSpec`/`PropertySchema`/`FormSchema`/`SchemaEngine`/`Selection`）与 `TransformParam→ParamSpec` 适配（同 target 编入，避免循环依赖）、解析器契约 / provider 注册 / SPI 与解码帧、数据地基（`Dataset` 门面 + `DatasetTable` 保活容器，数据本体在 Rust kernel）；全量模式编，`PS_WORKBENCH_ONLY=ON` 时跳过                                                                                                                                                                                                                                                                                       |
| `src/plotscope/dataengine/common/services/`                                                  | 契约层 | `ps_dataengine_services`（INTERFACE）                                                                                                                                               | 数据引擎对工作台暴露的取数契约：`IDataEngineService`（打开的数据集容器 / 摄取编排 / 派生序列的唯一访问面）+ `kDataEngineServiceId` 与 `serviceFrom`；只带头，不带实现                                                                                                                                                                                                                                                                                                                                                                                                                                                         |
| `src/plotscope/dataengine/services/`                                                         | 机制库 | `ps_dataengine_service`（OBJECT）                                                                                                                                                   | 取数口的进程级实现 `DataEngineService` + 自注册 TU（静态对象把 descriptor 塞进 DI 容器）；OBJECT 而非 STATIC，避免未被引用的自注册目标文件被丢弃                                                                                                                                                                                                                                                                                                                                                                                                                                                                              |
| `src/plotscope/workbench/contrib/<包>/`                                                      | 业务包 | `ps_contrib_dataload` · `ps_contrib_plot` · `ps_contrib_protocol` · `ps_contrib_analysis` · `ps_contrib_workspace` · `ps_contrib_report` · `ps_contrib_examples_hello` 及各 `*_gui` | Workbench Contribution 包；默认全量编译全部编入，`PS_WORKBENCH_ONLY=ON` 时外围 contrib（scripting / protocol / plot / dataload / mcp / recording 等）统一跳过，`examples/hello` 夹具两种模式都编但都不进 `plotscope-minimal` 闭包（内置编辑器 Scintilla 已归位 minimal，见上 `ps_editor_scintilla`）                                                                                                                                                                                                                                                                                                                          |
| `src/plotscope/workbench/contrib/scripting/`                                                 | 业务包 | `ps_contrib_scripting`                                                                                                                                                              | 普通 Workbench Contribution：Lua 编辑器 + `LuaEngine`；只在全量模式编（`PS_WORKBENCH_ONLY=ON` 时跳过），只链产品目标，不进 minimal 闭包                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       |
| `src/minimal/editor/browser/widget/scintilla/`                                               | 契约层 | `ps_editor_scintilla`                                                                                                                                                               | Scintilla 文本编辑器控件核心（对位 VSCode `editor/browser/widget/codeEditor/` 的 CodeEditorWidget）：Widget / FindWidget / LexerFactory；链 vendored `scintilla`/`lexilla`，属 minimal 内置编辑器，随产品目标链接。各编辑器贡献按基准拆分为独立控制器（见下行 `editor/contrib/<feature>/browser/`），widget 只做装配与转发（对位基准 CodeEditorContributions 模式）                                                                                                                                                                                                                                                           |
| `src/minimal/editor/browser/`                                                                | 契约层 | `ps_editor_scintilla`（editorExtensions.*）                                                                                                                                         | `editorExtensions.{h,cpp}`（对位 VSCode `editor/browser/editorExtensions.ts`）：registerEditorContribution / EditorContributionInstantiation（Eager/AfterFirstRender/BeforeFirstInteraction/Eventually/Lazy，:34）/ IEditorContributionDescription / EditorContributionRegistry（:592）+ EditorExtensionsRegistry 命名空间；registerEditorAction/EditorCommand/diffEditorContribution 随对应机制立项补齐，不注册空壳                                                                                                                                                                                                          |
| `src/minimal/editor/browser/widget/codeEditor/`                                              | 契约层 | `ps_editor_scintilla`                                                                                                                                                               | `codeEditorContributions.{h,cpp}`（对位 VSCode 同名 :14 的 CodeEditorContributions）：编辑器贡献每实例装配件——注册表收集描述、按实例化策略创建（Eager 即时；AfterFirstRender 首渲染；Eventually 5s；get(id) 对位 codeEditorWidget.ts:1086 的 getContribution）；服务注入以编辑器访问器承载（语言差异登记）                                                                                                                                                                                                                                                                                                                    |
| `src/minimal/editor/browser/contrib/scintilla/`                                              | 契约层 | `ps_editor_scintilla`                                                                                                                                                               | Scintilla 文本编辑器贡献注册（对位 VSCode `workbench/contrib/codeEditor/browser/`）：editorDeclaration + provider + 查找命令；与 widget 同属 `ps_editor_scintilla` target                                                                                                                                                                                                                                                                                                                                                                                                                                                     |
| `src/minimal/editor/contrib/{folding,codelens,stickyScroll,find}/browser/`                   | 契约层 | `ps_editor_scintilla`                                                                                                                                                               | 编辑器贡献控制器，路径/类名/ID 逐字对位基准（`folding.ts`→FoldingController、ID `editor.contrib.folding`（folding.ts:70）；`codelensController.ts`→CodeLensContribution、ID `css.editor.codeLens`（:31）；`stickyScrollController.ts`→StickyScrollController、ID `store.contrib.stickyScrollController`（:52）+ `stickyScrollContribution.cpp` 对位 stickyScrollContribution.ts 的注册件；`findWidget.*`→FindWidget 对位基准 editor/contrib/find/browser/findWidget.ts）；`stickyScrollProvider.h` 对位 stickyScrollProvider.ts 纯逻辑；2026-12-15 从 widget 拆出并接入 registerEditorContribution 注册机制（290 ctest 兜底） |
| `src/minimal/editor/common/model/bracketPairsTextModelPart/`                                 | 契约层 | 编入 `ps_editor_scintilla`（header-only）                                                                                                                                           | 括号对彩色化模型层（对位 VSCode 同名目录）：`bracketPairsImpl.h`（纯计算，对位 bracketPairsImpl.ts）+ `colorizedBracketPairsDecorationProvider.h`（对位同名 :20 的配置状态与装饰产出）；Scintilla indicator 绘制留在 widget（载体差异）                                                                                                                                                                                                                                                                                                                                                                                       |
| `src/minimal/workbench/contrib/debug/browser/`                                               | 契约层 | `ps_editor_scintilla`                                                                                                                                                               | `breakpointEditorContribution.*`（对位 VSCode `workbench/contrib/debug/browser/breakpointEditorContribution.ts:1184`，类名 BreakpointEditorContribution）：断点/暂停行 marker、glyph margin 点击增删断点；`debug.contribution.cpp` 对位 debug.contribution.ts:111 的注册件（`BREAKPOINT_EDITOR_CONTRIBUTION_ID = 'editor.contrib.breakpoint'`，debug.ts:126）；断点状态唯一源仍是 `debug/common` 的 DebugModel；callStack/DebugEditorContribution 未立项，不注册空壳                                                                                                                                                          |
| `src/plotscope/workbench/contrib/dataload/`                                                  | 业务包 | `ps_contrib_dataload`                                                                                                                                                               | 普通 Workbench Contribution（取数走数据引擎契约）：六个贡献（`core.data` / `core.dataset` / `core.dataTable` / `core.dataFileViewer` / `core.dataExplorer` / `core.dataLoad`）外加格式发现 `core.dataLoad.formats`——数据命令与 Ribbon、状态栏、数据表格 customEditor、`data.load` 来源画廊、数据集树 view；只在全量模式编（`PS_WORKBENCH_ONLY=ON` 时跳过），只链产品目标，不进 minimal 闭包                                                                                                                                                                                                                                   |
| `src/plotscope/toolbox/<领域>/`                                                              | 业务包 | `ps_toolbox_common` · `ps_toolbox_autopilot` · `ps_toolbox_automotive` · `ps_toolbox_robotics` · `ps_toolbox_gnss`                                                                  | 官方内置 Extension（`common` / `autopilot` / `automotive` / `robotics` / `gnss`）；保留格式声明层（FormatParser）与 SPI 解析器，默认全量编译编入，`PS_WORKBENCH_ONLY=ON` 时跳过                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| `src/plugin/<id>/`                                                                           | 业务包 | 规划中                                                                                                                                                                              | 第三方 Extension；运行时扫描 / 加载，数据走 C ABI，UI 走 uischema；目录尚未建立                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                               |
| `src/plotscope/workbench/contrib/common/{intent,uischema}/`                                  | 机制库 | `ps_intent` · `ps_uischema_widgets`                                                                                                                                                 | 跨包共用的机制库；`common/registry/`（通用容器 `OrderedTable`/`StaticTable`/`EntryBase`）业务表用 Qt 容器 `QMap`/`QList`                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| `src/plotscope/workbench/contrib/<包>/common/<机制库>/`                                      | 机制库 | `ps_context` · `ps_parsers_builtin` · `ps_protocol` · `fastplot` · `ps_arrow` · `ps_data_tablemodel`                                                                                | 单包引擎（摄取编排 / 内置解析器 / 协议 / 绘图 / 表格模型），物理寄居包内；这些机制库随所属包只在全量模式编（`PS_WORKBENCH_ONLY=ON` 时跳过），供 data.load 摄取与表格贡献使用                                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| `src/plotscope/workbench/contrib/recording/`                                                 | 机制库 | `ps_recording`                                                                                                                                                                      | 录制（sink）独立模块：格式(raw/mcap) × 后端(file/udp) 正交组合，进程级能力表 + 录制会话；数据贡献经契约链接，不反向依赖业务包                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 |
| `src/plotscope/dataengine/common/model/kernel/`                                              |   —    | Rust crate                                                                                                                                                                          | 数据平面（`ps-abi` / `ps-cache` / `ps-dag` / `ps-ndf` / `ps-ops`），只经 `ps_kernel.h` 一个 C ABI 头进入                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                      |
| `src/3rdparty/`                                                                              |   —    | —                                                                                                                                                                                   | vendored 第三方（lua / saribbon / ads / nanoarrow / scintilla+lexilla），不改其内部实现                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                       |

跨层 include 一律写相对 `src/` 的完整路径（`ps_minimal` 已把 `src/` 导出为 include 根），如 `#include "workbench/services/views/common/viewsService.h"`。

### 术语定标（一律沿用 VSCode 原名，禁止自造同义词）

| 术语                        | 名称               | 内容                                                                                                                   | 载体                                                             |
| --------------------------- | ------------------ | ---------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------- |
| **Workbench Contribution**  | 工作台贡献         | 随产品目标编译、由工作台按 `LifecyclePhase` 实例化的功能单元；没有扩展清单，声明面在 `initialize()` 里自己完成         | `IWorkbenchContribution` + `WorkbenchContributionsRegistry`      |
| **Extension**               | 扩展               | 带 `ExtensionDescription`、`activationEvents`、`contributes` 的功能单元；分官方内置与第三方两种来源                    | `ExtensionDescription` + `parseManifestContributes`              |
| **Built-in Extension**      | 官方内置 Extension | 随宿主编译 / 链接，不做动态扫描；`registerBuiltinExtension(description, factory)` 登记                                 | `ExtensionService::registerBuiltinExtension`                     |
| **Third-party Extension**   | 第三方 Extension   | 运行时扫描 / 加载动态库；`registerExtension(description, factory)` 登记；数据走 C ABI，UI 走 uischema                  | `ExtensionScanner` / `NativeExtensionLoader` / `ps_native_abi.h` |
| **IExtensionContributions** | 贡献清单           | 仅 Extension 使用的声明面纯数据（`commands` / `views` / `customEditors` / `configuration` / `colors` …），只描述不执行 | `parseManifestContributes` 解析成 `IExtensionContributions`      |
| **ActivationEvent**         | 激活事件           | 仅 Extension 使用的激活条件（`*` / `onStartupFinished` / `onCommand:<id>`），字符串精确匹配                            | `ExtensionService::activateByEvent`                              |
| **API 门面**                | `ps_minimal`       | 空工作台对外的唯一导出面（INTERFACE 库），扩展只链它，不逐个链外壳实现                                                 | `src/CMakeLists.txt`                                             |

三类不混用：Workbench Contribution 不装成 Extension；内置 Extension 不靠动态扫描；第三方 Extension 不改壳源码。`Module`、`Pack`、`mount()/unmount()`、"同进程扩展"等旧说法不得出现在新增代码与新写文档中。

### 依赖方向（严格向下，禁止逆向）

```text
地基      事件 / 常量（INTERFACE，无状态；Result 在 contrib）
  ↑
机制库    base/browser 控件库 · instantiation · commands · theme
          configuration · log · product
          + plotscope/workbench/contrib/*/common 下的 dataset / context / protocol / parser
            parser_core / parsers_builtin / uischema / uischema_widgets
            fastplot / arrow / data_tablemodel / recording
  ↑
契约层    工作台契约与服务：workbench/common 契约（workbench / views /
          actions / contributions）· workbench_actions · statusbar ·
          platform/*_service · editor 契约与 ps_editor_scintilla
  ↑
业务包    plotscope/workbench/contrib/<包>（Workbench Contribution）
          plotscope/toolbox/<领域>（官方内置 Extension，默认全量编译编入）
          plugin/<id>（第三方 Extension，规划）
  ↑
外壳      ps_workbench_browser / ps_workbench_theme（Parts · Layout ·
          Workbench · 内置贡献）
  ↑
入口      plotscope-minimal（GUI）· plotscope（产品）· plotscope-minimal-cli（headless）
```

依赖只能由上层指向下层。**禁止下层依赖上层、禁止业务包之间横向依赖**（包与包只经契约层协作，不互相 include、不互相链接）。

### 各单元定位卡

#### 地基 `minimal/base/common`（`ps_foundation`）

| 项       | 内容                                                      |
| -------- | --------------------------------------------------------- |
| 定位     | 最底层纯契约：值类型、事件、公共常量（Result 在 contrib） |
| 放什么   | 无状态的值语义类型、模板、别名                            |
| 禁放什么 | 任何有状态对象、Qt Widgets、业务逻辑                      |
| 可依赖   | Qt::Core、系统库                                          |

#### 机制库

两处落点：`minimal/base/*` + `minimal/platform/{instantiation,commands,theme,configuration,log,product}`，以及 `plotscope/workbench/contrib/<包>/common/*`。

| 项       | 内容                                                                   |
| -------- | ---------------------------------------------------------------------- |
| 定位     | 可复用的机制能力——纯函数/类型/常量/契约接口，谁用谁在上层实例化        |
| 放什么   | 数据结构与算法、契约接口定义、纯 metadata                              |
| 禁放什么 | 全局活实例、单例、服务定位器、对上层（契约层及以上）的依赖             |
| 可依赖   | 地基、Qt::Core、同单元内明确申明的库（见依赖矩阵）                     |
| 判定     | "换一个产品也还在"的逻辑才下沉到这里；只服务某个扩展包的实现留在业务包 |

各库定位：

| 库                                      | 定位                                                                                      |
| --------------------------------------- | ----------------------------------------------------------------------------------------- |
| `ps_base_browser`                       | 通用控件级底座（actionbar / compositebar / grid / iconRegistry），多包共用，零业务        |
| `ps_instantiation`                      | 按 id 注册/取用服务实例；只依赖 Qt Core，headless 可用                                    |
| `ps_commands`                           | 命令注册表、键位、`when` 表达式求值（`ContextKeyExpr` 三层作用域）                        |
| `ps_theme`                              | 主题 token 纯色表（`ThemeTokens`，QColor 值类型，无 Widgets）                             |
| `ps_configuration`                      | 配置读写（扁平 `scope/key`，Application / Workspace / Resource 三种 scope）               |
| `ps_log`                                | 日志通道与级别                                                                            |
| `ps_product`                            | 产品 spec（窗口标题、关于页、默认布局等身份的唯一定义处）                                 |
| `ps_dataset`                            | 数据集与仓库句柄（数据本体在 Rust kernel）                                                |
| `ps_context`                            | 摄取编排（读字节 → 扇出解析器 → 落库 Dataset）                                            |
| `ps_parser_core` / `ps_parsers_builtin` | 解析器契约底座（ParserService/IByteSource/SPI）与内置解析器自注册实现                     |
| `ps_protocol` / `ps_parser`             | psproto 文档模型/编译/编解码；消息解析契约（`IMessageParser` / `ParserService` / SPI 头） |
| `ps_intent`                             | 意向类型与执行契约                                                                        |
| `ps_recording`                          | 录制（sink）独立模块：格式×后端能力表 + 录制会话；通用容器已删，改用 `QMap`/`QList`       |
| `ps_uischema` / `ps_uischema_widgets`   | 字段契约树 + `SchemaEngine`；唯一 Qt 渲染器在 `uischema_widgets`                          |
| `fastplot` / `ps_arrow`                 | 通用绘图能力库；Arrow 导入导出通道（纯转换，不碰 Qt GUI）                                 |

#### 契约层

落点 `minimal/workbench/common`、`minimal/workbench/browser/actions`、`minimal/workbench/services/*`、`minimal/platform/*_service`、`minimal/editor/*`。

| 项       | 内容                                                                                                |
| -------- | --------------------------------------------------------------------------------------------------- |
| 定位     | 工作台契约（扩展能做什么）+ 服务实现（工作台替扩展做什么）                                          |
| 放什么   | access 接口、`vscode.*` 服务接口、贡献注册表与生命周期、命令/视图/编辑器/状态栏/配置/主题服务的实现 |
| 禁放什么 | 具体业务格式与业务面板、任何业务包的头文件                                                          |
| 可依赖   | 地基、机制库、Qt::Core（服务实现可带 Widgets 接口类型，但默认实现不得 new QWidget）                 |
| 判定     | "协调谁来做、按什么顺序做"属于这里；"做什么业务"属于业务包                                          |

`ps_workbench_common` 与 `ps_statusbar` 是**同单元内的互链**（INTERFACE 与 STATIC 相互引用），按契约层统一处理，不构成倒挂。

#### 业务包：Workbench Contribution（`plotscope/workbench/contrib/<包>`）

| 项       | 内容                                                                                                                       |
| -------- | -------------------------------------------------------------------------------------------------------------------------- |
| 定位     | 普通工作台贡献——一个功能一个目录，随产品目标链接，由工作台按 `LifecyclePhase` 实例化                                       |
| 放什么   | `ps_contrib_<x>`（headless，只链 Qt Core）+ 需要时 `ps_contrib_<x>_gui`（Qt Widgets 部分），同目录两 target                |
| 登记     | `registerWorkbenchContribution(id, descriptor, phase)`；进程级用 `registerWorkbenchContribution2(id, descriptor, phase)`   |
| 声明     | 没有 `ExtensionDescription` / `activationEvents` / `contributes` 集中清单；`initialize()` 自己 `declare()` 并注册 provider |
| 禁放什么 | 其他包的私有头与实现、外壳实现细节、扩展清单                                                                               |
| 可依赖   | 地基 / 机制库 / 契约层、**`ps_minimal`（唯一允许依赖的外壳 target，API 门面）**、Qt                                        |
| 禁依赖   | 其他包（横向硬线）、`ps_workbench_browser` / `ps_workbench_theme` 等外壳实现、入口                                         |
| 隔离     | 包间只经契约层协作；不直接 include 对方头文件                                                                              |

`examples/hello` 是例外：它是演示内置 Extension 的示例库，不是普通 Contribution 模板，也不随 `plotscope-minimal` 链接。

#### 业务包：官方内置 Extension（`plotscope/toolbox/<领域>`）

| 项       | 内容                                                                                                             |
| -------- | ---------------------------------------------------------------------------------------------------------------- |
| 定位     | 随宿主编译 / 链接的官方扩展，按业务领域组织                                                                      |
| 登记     | `registerBuiltinExtension(description, factory)`                                                                 |
| 清单     | `ExtensionDescription` + `activationEvents` + `contributes`；`isBuiltin=true`                                    |
| 当前状态 | 默认全量编译编入（格式声明层 + SPI 解析器），`PS_WORKBENCH_ONLY=ON` 时跳过；旧 `Pack` 机制已删，改造按本契约进行 |

#### 业务包：第三方 Extension（`plugin/<id>`，规划）

| 项      | 内容                                                                                           |
| ------- | ---------------------------------------------------------------------------------------------- |
| 定位    | 第三方扩展，运行时扫描 / 加载，不改壳源码                                                      |
| 登记    | `registerExtension(description, factory)` + `ExtensionScanner` / `NativeExtensionLoader`       |
| 清单    | `package.json` 的 `ExtensionDescription`、`activationEvents`、`contributes`；`isBuiltin=false` |
| 数据/UI | 数据走 C ABI；贡献走 `IWorkbenchContribution`；UI 走 uischema                                  |

**API 门面裁定**：业务包 → `ps_minimal` 是唯一合法的向上链接，与 VSCode"扩展依赖 `vscode` API、不链 workbench 实现"同构。业务包直链外壳实现由 `cmake/WorkbenchLinkGuard.cmake` 在 configure 期硬拦。

#### 外壳（`ps_workbench_browser` / `ps_workbench_theme`）

| 项       | 内容                                                                                                                                               |
| -------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| 定位     | Widgets 外壳：Parts、Layout、Workbench 装配、内置贡献                                                                                              |
| 放什么   | MainWindow/Ribbon/Dock 容器、Part 与 Layout、视图容器模型、主题状态与图标渲染、内置 Settings/Files/Output/QuickAccess/Keybindings/Diagnostics 贡献 |
| 禁放什么 | 业务格式解析、业务对话框与领域面板、任何 `ps_contrib_*` 头文件与链接                                                                               |
| 可依赖   | 地基 / 机制库 / 契约层、Qt Widgets/Gui/Core、SARibbon、Qt-ADS                                                                                      |
| 禁依赖   | 业务包（链接关，`cmake/WorkbenchLinkGuard.cmake` 硬拦）、入口                                                                                      |

`ps_workbench_theme` 单独成库（不是并进 `ps_workbench_browser`）：主题是被依赖的服务，扩展的专属视图也要取色；并进外壳库会让视图被迫链接整个外壳。

#### 入口（`minimal/code`）

| 项       | 内容                                                                                                                                  |
| -------- | ------------------------------------------------------------------------------------------------------------------------------------- |
| 定位     | 进程组合根：创建唯一实例、装配工作台、启动                                                                                            |
| 放什么   | `gui_main.cpp`（`plotscope-minimal` / `plotscope`）、`cli_main.cpp` / `CliArgs` / `CliProcessMain`（`plotscope-minimal-cli`）         |
| 禁放什么 | 业务逻辑、格式分支、具体 UI 构建                                                                                                      |
| 可依赖   | 全部下层；`plotscope-minimal` 只链 `ps_minimal` + 外壳库，业务包一个都不许进闭包；`plotscope` 复用同一入口并链 `ps_contrib_scripting` |

Windows 上两个 GUI 产物是 GUI 子系统（`WIN32_EXECUTABLE`，对位 VSCode `Code.exe`）：双击不挂控制台窗口；从终端启动时入口首行 `routeStdioToConsole(false)` 接回父控制台（对位 Electron `electron_main_win.cc` 调 Chromium `base::RouteStdioToConsole`）。stdout/stderr 已被重定向时保持原重定向（ctest 依赖），`PS_NO_ATTACH_CONSOLE=1` 豁免；headless CLI 产物是控制台子系统，不走这条路径。

### UI 归属与装载契约（扩展如何写 UI）

**素材物理聚合，编译期分离**：一个扩展的全部素材（headless 逻辑、专属面板、对话框、模型）放在自己的包里，靠 CMake 拆两个 target：

| target               | 内容                        | 链接面                                  |
| -------------------- | --------------------------- | --------------------------------------- |
| `ps_contrib_<x>`     | headless 部分，只链 Qt Core | CLI 与 GUI 都装载                       |
| `ps_contrib_<x>_gui` | Qt Widgets 部分             | 只被 GUI 侧链接，CLI 二进制里物理不存在 |

**任何功能单元都不直接碰 MainWindow**，按类别走各自通道：

1. **Workbench Contribution**：没有 manifest；`initialize()` 里 `declare()` 声明面并注册 provider，运行期 `IViewsService::openView(viewId)` / `IEditorService::openEditor(viewType, ref)` 按声明落区创建。
2. **官方内置 Extension**：`contributes` 是纯数据，由 `ExtensionService` 按 owner 绑定；工厂返回 `IWorkbenchContribution`；随宿主编译 / 链接，不做动态扫描。
3. **第三方 Extension**：`package.json` 声明，`ExtensionScanner` 扫描、`NativeExtensionLoader` 加载；数据走 C ABI，贡献走 `IWorkbenchContribution`，UI 走 uischema。

**装载链**：

- Contribution：进程级 `registerWorkbenchContribution2()` 登记 → `WorkbenchContributionsRegistry` 按 `LifecyclePhase` 实例化（重复 id 拒绝，`disposeAll` 逆序）。
- 内置 Extension：`registerBuiltinExtension()` → `ExtensionService` 按 `activationEvents` 激活 → `bindContributedSurfaces()` 挂 `contributes`。
- 第三方 Extension：`--extensions-dir` 扫描 → `registerExtension()` → 同上激活与绑定。

**禁止**：

- headless target 链 Qt Widgets、include 任何 `*_gui` 头
- 扩展直接 `new` 其他扩展的面板或持有窗口对象，把运行态藏进 Widget
- 业务面板放进外壳的 `workbench/contrib/`（那里只放与业务无关的内置贡献）

#### when 可见条件

动作/面板/视图标题项的可见性用 `when` 串表达，**注册表只存字符串**，求值统一归 `ps_commands` 的 `ContextKeyExpr`。白名单语法：`!`、`&&`、`||`、括号；比较 `==` `!=` `<` `<=` `>` `>=`；集合 `in` / `not in`；正则 `=~`；未定义键求值为假，解析失败折成恒假并带 error。三层作用域（内层覆盖外层）：`Shell`（`region.active` 等）、`Panel`（`view.active` 等）、`View`（`selection.kind` 等）。

### 支撑目录

| 目录                                            | 定位          | 约束                                                                           |
| ----------------------------------------------- | ------------- | ------------------------------------------------------------------------------ |
| `src/3rdparty/`                                 | 第三方源码    | vendored（lua / saribbon / ads / nanoarrow）；不改内部实现，不向外扩散其头文件 |
| `src/plotscope/dataengine/common/model/kernel/` | Rust 数据平面 | 数据本体、LOD、缓存、算子；只经 `ps_kernel.h` 一个 C ABI 头进入，无 Qt         |
| `cmake/`                                        | 构建期守卫    | 只做静态可判定的边界检查；规则只加严不放宽                                     |
| `tests/`                                        | 测试 target   | 可依赖任意层做验证；不被任何生产 target 依赖                                   |
| `tools/`                                        | 开发/CI 脚本  | 构建、打包、preflight 门禁                                                     |

**现状与规划**：

- `src/plotscope/toolbox` 是业务包里的官方内置 Extension 落点，默认全量编译（`PS_WORKBENCH_ONLY=OFF`）编入格式声明层与 SPI 解析器；`PS_WORKBENCH_ONLY=ON` 时跳过。装配按 `src/plotscope/toolbox/AGENTS.md` 的契约维护。
- `src/plugin` 是业务包里的第三方 Extension 落点，目录尚未建立；建立后按 `package.json` 扫描 + 动态库加载 + C ABI/uischema 契约接入。

**命名撞车的裁定**：`ps_parser`（精确名）是机制库里的协议解析契约库（`plotscope/dataengine/common/parser`，含 IMessageParser→uischema，工作台模式不编）；`ps_parser_core`（同目录）是其无 uischema 依赖的底座（ParserService/IByteSource/SPI），`ps_parsers_builtin`（`plotscope/toolbox/common`）是内置解析器的 `PS_REGISTER_PARSER` 自注册 TU，两者均为机制库、只在全量模式编（`PS_WORKBENCH_ONLY=ON` 时跳过），供 data.load 摄取链。`ps_parser_blf` / `ps_parser_mdf` / `ps_parser_rosbag2`（`^ps_parser_` 前缀）是工具箱里的格式解析器，属业务包、不属机制库。链接守卫按 `^ps_parser_` 前缀把它们留在业务黑名单里，一个 target 即使被认领进某个单元，只要前缀在业务集合里，照样不许进工作台闭包。

### 依赖矩阵（可依赖 = ✓，禁止 = ✗）

| 从 \ 到 | 地基 |   机制库   |   契约层   |  业务包  |      外壳       | 入口 |
| ------- | :--: | :--------: | :--------: | :------: | :-------------: | :--: |
| 机制库  |  ✓   | 同单元受限 |     ✗      |    ✗     |        ✗        |  ✗   |
| 契约层  |  ✓   |     ✓      | 同单元受限 |    ✗     |        ✗        |  ✗   |
| 业务包  |  ✓   |     ✓      |     ✓      |  ✗ 横向  | 仅 `ps_minimal` |  ✗   |
| 外壳    |  ✓   |     ✓      |     ✓      | ✗ 链接关 |        ✓        |  ✗   |
| 入口    |  ✓   |     ✓      |     ✓      |    ✓     |        ✓        |  ✓   |

机制库同单元依赖按库定位单向（`uischema_widgets` → `uischema`、`ps_context` → `ps_dataset`、`ps_parsers_builtin` → `ps_parser_core` 等），不允许反向；契约层同单元只允许契约与实现之间的既定互链。

### 新增代码判定顺序

1. 纯值语义/契约、无状态？→ 地基 `ps_foundation` 或对应机制库
2. 换一个产品也还在的可复用机制？→ 机制库对应库（在哪个包目录下不影响归属）
3. 是工作台替扩展做的事（服务/契约/注册表）？→ 契约层
4. 是某个业务功能的一部分（Contribution + 专属视图）？→ 业务包 `plotscope/workbench/contrib/<包>` 的 `ps_contrib_<x>` / `ps_contrib_<x>_gui`
5. 是官方内置扩展？→ 业务包 `plotscope/toolbox/<领域>`，按 `registerBuiltinExtension` 契约
6. 是第三方扩展？→ 业务包 `plugin/<id>`，按扫描 / 动态库 / C ABI / uischema 契约
7. 是外壳装配、Part、内置贡献？→ 外壳
8. 是创建实例、装配启动、进程入口？→ 入口

判不清时按"依赖更低层能完成任务就放低层"处理。**禁止重建 core 或任何"暂存层"。**

### 强制机制

判据分两处，各自用自己的词汇，不互相抄：

1. **目录可见性与业务登记面** `tools/ci/architecture-visibility.toml`：每条 `[[include]]` 说一个源路径能 include 什么（forbid → allow → 默认拒绝）；每条 `[[token]]` 说一个业务包该出现什么登记点、不许出现什么。configure 期由 `cmake/VisibilityGuard.cmake` 执行，违约直接 `FATAL_ERROR`；`tools/ci/check-architecture-visibility.py` 用同一份契约做增量与全量判定。
2. **链接面** `cmake/WorkbenchLinkGuard.cmake`：链接属性只存在于 target 上，所以判据用 target 名与目标前缀——工作台直接链接面零业务包、产物传递闭包零业务包（OBJECT 库一并展开）、业务包不直链外壳实现、产物必链 ADS 与 SARibbon。业务 target 由目录树收集，不写目标清单。
3. **配套**：`cmake/LibBoundaryGuard.cmake` 查 libs 逃逸 include / 单例 / 上层依赖；正则不可靠的项（服务定位器取用、namespace 语义、业务逻辑渗透）靠 code review 与架构测试。
4. 守卫规则**只许加严，不许为绕过加豁免**；确需跨界的，先改契约与文档，再改守卫，并在 PR 里给出反证（临时构造违规 → configure 必须红 → 回滚恢复绿）。

## 附录 A 工具箱的领域分类

**工具箱 = 四个业务方向（飞控 / 汽车 / 机器人 / 卫导）+ 通用 + 视频**。

- **领域是分类维度，不是边界**：`Domain` 枚举只有 6 个值（General/Autopilot/
  Automotive/Robotics/Gnss/Video），工具箱按 `(kind, domain)` 二维索引贡献；
  新增领域 = 枚举加一个值 + `plotscope/toolbox/<域>/` 建包，其余代码不动。
- **格式是领域内的能力**：一个格式驱动（IMessageParser）总属于一个领域——
  CSV/自定义协议/Pspx 归通用，ULog 归飞控，NMEA 归卫导；同一领域可以有
  任意多个格式、分析应用、面板、脚本。
- **目录结构即领域结构**：
  `plotscope/toolbox/common|autopilot|automotive|robotics|gnss/`（知识层，纯数据，
  CLI 也链接）+ `plotscope/toolbox/<域>/gui/`（呈现层，QWidget 面板，只 GUI 链接，
  依赖方向呈现层 → 装配期 provider 注册（`installXxxViewFactories`），绝不依赖 ps_workbench_browser）。
- **CLI 按领域分组展示**：`--list-parser` 按通用 → 飞控 → 汽车 → 机器人 → 卫导 → 视频的顺序
  分节列出驱动；`driversByDomain(domain)` / `domainName(domain)` 是
  查询契约（test_architecture 断言覆盖领域归属与中文域名）。

## 附录 B 脚本工作台与 Lua 调试器

**脚本工作台**：四个独立 ADS 停靠面板（`ScriptPanels.cpp`，由 `ScriptViewFactories`
装配 views/editor 声明 + provider，`ps_module_script_gui` 目标库）——

- `script.files`（`PrimarySidebar`，脚本库）/ `script.editor`（中央页签，**按需创建**，
  不与画布争位）/ `script.debug`（`SecondarySidebar`，调用栈+变量+API 速查）/
  `script.console`（`Panel`，持久 VM REPL）；
- 面板间协作零新机制：全部走 `ViewActionService` 的 viewAction 通道
  （`script.open/.new/.goto/.console.append/.debug.update/...`）。

**引擎归 ScriptModule（层契约）**：`ps_module_script_gui` 禁止横向依赖
`ps_module_script`，编辑器/控制台的执行、REPL 求值、调试运行都经
`script.workbench.*` viewAction 通道发回模块（`ScriptModule::registerWorkbenchActions`），
引擎在模块侧创建/持有，GUI 层只收发 JSON 参数。

**Lua 调试器 v1**（`LuaEngine::runStringDebug`）：

- `debug.sethook` 行钩子 + 断点集合（只认本 chunk，库函数行号不误停）+
  嵌套 QEventLoop 暂停/继续协议；调试运行**停在首条指令行**（标准 Lua 语义，
  `local function` 的 CLOSURE 挂在 `end` 行）；
- 单步语义：跳过=同深度、进入=任意行、跳出=深度回退；停止经 hook 内
  `luaL_error` 中断执行，VM 中断后仍可复用；
- 暂停快照：行号 / 当前帧局部变量 / 调用栈，经 `script.debug.update`（调试
  面板树）+ `script.debug.pause`（编辑器行高亮）双通道上报；
- 暂停期 REPL：`debugEvaluate` 在**新协程**上求值（lua_newthread 会继承钩子，
  必须摘除；挂起的主线程栈不可再入，新协程是唯一正解），与主线程共享全局表；
- Ribbon"脚本"页签：file（新建/打开）/ run（运行当前/调试运行）/ 控制台三组
  动作，`commandId` 留空走 viewAction 通道（按 action id 派发），与面板 F5/F7、
  脚本 `app.view(id)` 同一条路径；无 GUI 前台时报错明确。

验收：`ps_test_lua_engine`（断点命中快照/三种单步/停止/暂停期 REPL 六组用例）+
`ps_test_gui`（三侧栏、编辑器按需创建、Ribbon 贡献、runCurrent 同路径）。

## 附录 C 数据表格查看器

**只读随机访问（libs/dataset，无 GUI 依赖）**：`Dataset::readTimeRows /
readColumnRows` 按**行号**区间读取（区别于 readWindow 的按时间窗口+抽稀）——
循环 `ps_dataset_value_at`（Rust 列存 O(1) 随机访问，null 返回码 2 → NaN 占位），
时间轴经 µs 量化往返（测试用 1e-9 容差比对）。只取可见页，C++ 常驻 O(页大小)。

**懒加载模型**：`ps_data_tablemodel`（纯 QtCore 静态库）——
`DataTableModel` = QAbstractTableModel + QCache 页缓存（1024 行/页，64 页 LRU）；
`data()` 只做查页+格式化，百万行翻页/跳转 <100ms 是硬验收线（实测 0ms）。
时间列固定第 0 列，null 显示空串，竖向表头行号从 1 起。

**编辑器与联动**：数据表格作为 customEditor（`workbench.editor.dataTable`），由
`DataTableEditorContribution` 声明并注册 provider，资源形如 `dataset:/<id>/<table>`。
`data.table.open` 命令与数据集树双击共用一条打开路径，经 `IEditorService` 按需打开页签。
数据集树是 `core.dataExplorer` 声明的 view，随数据中枢 `datasetAdded/datasetRemoved` 刷新。

**外壳去重**：`ViewsService::openView` 按 viewId 缓存既有面板
（QPointer 兜底：页签关闭后缓存失效可重建）——重复"打开"是聚焦语义，
不再堆叠页签；脚本编辑器同样受益。

验收：`ps_test_data_table`（含 100 万行 <100ms 与统计一致性）+
`ps_test_dataset_standalone`（随机区间=全量）+ `ps_test_gui`（按需创建/同步/复用）。
