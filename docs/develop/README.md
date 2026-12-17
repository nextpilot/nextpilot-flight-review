# 开发文档

这里只写开发步骤和当前约定。架构设计、方案取舍和历史记录放 [`../design/`](../design/README.md)，不在这里重复。

| 要做什么                      | 先看                                                                                                                                               |
| ----------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| 第一次上手                    | [`../../src/README.md`](../../src/README.md) → [架构设计记录](../design/architecture.md) → [编译与构建](building.md)                               |
| 配环境、编译、运行            | [编译与构建](building.md)                                                                                                                          |
| 配依赖镜像、ccache、PCH       | [构建加速](build-acceleration.md)                                                                                                                  |
| 跑测试、加测试                | [测试](testing.md)                                                                                                                                 |
| 提交、推送前自查              | [推送前门禁](push-gate.md)                                                                                                                         |
| 新增 Contribution / Extension | [扩展注册与贡献机制](extension-registration.md)                                                                                                    |
| 加设置、状态、会话恢复        | [持久化与会话恢复](persistence.md)                                                                                                                 |
| 写 uischema 表单              | [uischema 语法](uischema-syntax.md)                                                                                                                |
| 读协议语义                    | [`../../src/plotscope/workbench/contrib/protocol/common/protocol/SPEC.md`](../../src/plotscope/workbench/contrib/protocol/common/protocol/SPEC.md) |

性能基线、VSCode 命名对位和方案对比属于设计参考，见 [`../design/README.md`](../design/README.md)，不放开发步骤。

## 阅读顺序

第一次接手代码按这个顺序：

1. 根目录 [`AGENTS.md`](../../AGENTS.md) 的硬边界。
2. [`../../src/README.md`](../../src/README.md) 看四个目录和三类接入。
3. 架构设计记录的开头看当前结构与启动链路。
4. [编译与构建](building.md) 配环境并构建。
5. [测试](testing.md) 跑一遍当前测试面。

改分层、加目录前先读架构设计记录的分层与目录归属一节。它同时是目录归属的人类权威；机器规则在 `tools/ci/architecture-visibility.toml`（include 与登记面）和 `cmake/WorkbenchLinkGuard.cmake`（链接面）。

## 文档纪律

- 新增文档只回答“怎么做”，不重述架构、VSCode 基线或目录树。
- 能并进现有文档的，不新开文件；过程记录、审计、一次性方案不进 `develop/`。
- 引用只在读者确实需要下一步操作时保留，不做装饰性互链。
