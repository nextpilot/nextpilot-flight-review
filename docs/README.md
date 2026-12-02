# PlotScope 文档

文档按用途分目录，和代码同仓维护。

| 目录                            | 放什么                                         | 读者   |
| ------------------------------- | ---------------------------------------------- | ------ |
| [`manual/`](manual/README.md)   | 安装后的使用说明、格式、绘图、变换、脚本与设置 | 用户   |
| [`develop/`](develop/README.md) | 开发步骤、构建、测试、扩展接入与约定           | 开发者 |
| [`design/`](design/README.md)   | 架构设计、恢复模型、渲染契约与方案对比         | 开发者 |
| [`roadmap/`](roadmap/README.md) | 长期规划、路线分段、里程碑设计文档             | 所有人 |
| [`screenshots/`](screenshots/)  | 界面截图，按功能命名                           | 所有人 |
| [`prototype/`](prototype/)      | 可评审的单文件 UI 原型                         | 所有人 |

## 查看原型

直接用浏览器打开 [`prototype/PlotScope-工作区原型.html`](prototype/PlotScope-工作区原型.html)。单文件自包含，不依赖本地服务、不联网。

## 约定

- 仓库级架构边界见根目录 [`../AGENTS.md`](../AGENTS.md)。
- 已实现的能力写进 `manual/`，开发步骤写进 `develop/`，设计决策与取舍写进 `design/`，长期规划写进 `roadmap/`。
- 任务不写仓库文件：一律在 gitee issue 跟踪（里程碑挂 Milestone）。
- 扩展接口的使用步骤写进 `develop/`；被否决的方案随删除清理，设计记录只留在 `design/`。
- 文档与原型不进安装包；安装包里的 `docs/` 只放许可与第三方声明。
