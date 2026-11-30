# AGENTS.md · minimal/base

VSCode `vs/base` 对位：无业务、无进程装配，只放跨层共用的基础契约与小工具。

- 允许：`Result`、`Subscription`、`IDisposable`、`Dimension`、ActionBar/CompositeBar 等纯基础件。
- 禁止：业务词（dataset/plot/intent/report/pack）、QWidget 业务视图、服务定位器、单例。
- 依赖只能往下，不得 include `platform/`、`workbench/` 或 `src/contrib`。
