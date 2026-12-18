# dataengine/contrib —— 数据引擎的自带贡献

对位 VSCode 里的 `editor/contrib/**`：`dataengine/` 相当于 `editor/`（数据引擎），
`dataengine/contrib/` 是数据引擎自己的内置贡献——**数据能力本身**，不是消费者。

## 这里放什么

- **格式的解析与探测实现**：`common/` 里的 `CsvParser` / `CsvFormatParser` /
  `CsvImportProbe`（逗号分隔文本）、`CustomProtocolParser` /
  `CustomProtocolFormatParser`（自定义二进制协议，解码内核在 `dataengine/common/protocol`）、
  `PspxParser`（pspx 包）。判据一句话：**它回答「这串字节/这行文本是什么数据、怎么变成
  顺序段或批」**，换谁来用都成立，与有没有界面、界面长什么样无关。
- **算子与过滤器的内置实现**：与脚本算子共用同一份算子契约，属自带能力；当前尚未迁入。

## 这里不放什么

- **表格编辑器的列/筛选/排序、绘图画布的游标/叠加/交互**：这些是**消费数据集的工作台贡献**，
  住 `workbench/contrib/<pack>/editors/**`。它们回答的是「人怎么看/怎么改这份数据」，
  依赖 `workbench/common/editor/*` 与 `resolverService`，方向上也回不到数据引擎。
- **领域格式的扩展包**（`autopilot` 的 ULog/apbin、`automotive` 的 blf/mdf、`robotics` 的
  rosbag2、`gnss` 的 NMEA）：这些是**内置扩展**，住 `toolbox/`，与 `workbench` 平级，
  以扩展面（注册面/激活）接入，不进数据引擎。
- **数据服务契约与实现**（`IDataEngineService` 一类）：契约属 `dataengine/common/services`，
  实现属 `dataengine/services`；进程与磁盘机制属 `platform`。

## 与 dataengine/common 的分工

`dataengine/common/` 是机制（parser SPI、model、transform、uischema、protocol 解码内核、
格式身份表），`dataengine/contrib/` 是自带的具体能力实现。机制不改、能力可增：新增一种
自带格式＝在本目录加一个包，不动 `dataengine/common/`。
