# src 目录

当前物理布局按 VSCode 的 `base / platform / workbench / code` 分层，产品根只有 `src/minimal`。

```text
src/
├── minimal/
│   ├── base/          通用基础设施
│   ├── platform/      平台服务（commands/configuration/instantiation/workspace/…）
│   ├── workbench/
│   │   ├── browser/   Workbench、Parts、Layout
│   │   ├── common/    跨层契约与接口
│   │   ├── contrib/   内建功能（files/settings/quickaccess/…）
│   │   └── services/  工作台服务（editor/extensions/statusbar/theme/…）
│   └── code/
│       ├── electron-browser/workbench/gui_main.cpp
│       └── node/cli_main.cpp
├── contrib/           业务扩展源码；默认只编译 examples/hello
├── toolbox/           领域工具箱源码；默认不编译
└── 3rdparty/          vendored 第三方源码
```

## 对位

| VSCode                               | 本仓库                                        |
| ------------------------------------ | --------------------------------------------- |
| `vs/base`                            | `src/minimal/base`                            |
| `vs/platform`                        | `src/minimal/platform`                        |
| `vs/workbench`                       | `src/minimal/workbench`                       |
| `vs/workbench/contrib`               | `src/minimal/workbench/contrib`               |
| `vs/code/electron-browser/workbench` | `src/minimal/code/electron-browser/workbench` |
| `vs/code/node`                       | `src/minimal/code/node`                       |

`src/contrib` 与 `src/toolbox` 是尚未接回工作台的业务扩展源码，不是当前产品层。它们默认跳过构建，接回时按 `docs/develop/workbench-first.md` 的步骤逐个恢复。

## 产物

| 目标 | 路径                                                   |
| ---- | ------------------------------------------------------ |
| GUI  | `build-minimal/src/minimal/code/plotscope-minimal`     |
| CLI  | `build-minimal/src/minimal/code/plotscope-minimal-cli` |
| 测试 | `build-minimal/tests/ps_test_*`                        |

`src/product`、`plotscope-gui`、`plotscope` 旧目标与旧装配层均已删除。
